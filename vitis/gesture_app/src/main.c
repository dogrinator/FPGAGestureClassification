#include "hardware.h"
#include "imu.h"
#include "pipeline.h"
#include "xil_cache.h"
#include "xil_io.h"
#include "xuartps.h"
#include "xiltimer.h"
#include "sleep.h"
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define UART_BASE 0xe0000000U
static g_pipeline pipeline;
static XUartPs uart;
static unsigned source_live=0, paused=1, pending, inference_busy, ready_window, finishing, acquisition_fault;
static uint32_t schedule_remainder;
static unsigned capture;
enum { SHOT_WAITING, SHOT_PREPARING, SHOT_RECORDING, SHOT_INFERENCE };
static unsigned shot_state, suppress_result;
static uint32_t shot_id,active_shot_id;
static uint64_t shot_started_at;
static uint32_t stream_epoch,active_epoch,switch_id;
static uint32_t sequence, failed_reads, missed_deadlines, tx_dropped, replay_gaps;
static uint32_t last_replay_seq;
static unsigned have_replay;
static uint64_t requested_at,next_request,last_sample_at,switch_at;
static uint64_t window_end_at,active_window_end_at;
static int16_t pending_window[G_MAX_SAMPLES*6];
static uint64_t filter_us, normalize_us, window_us, snapshot_us, output_queue_us;
static uint32_t processed_frames;
static uint64_t imu_report_at;
static unsigned imu_reported;
static uint32_t discarded_requests;
static uint64_t paused_at;
static uint32_t window_sequence,active_window_sequence;
static char tx[16384];
static unsigned tx_head,tx_tail;

static void emit(const char *format,...) {
    uint64_t start=hw_us();
    char line[768]; va_list args; va_start(args,format);
    int n=vsnprintf(line,sizeof(line),format,args); va_end(args);
    unsigned free=(tx_tail+sizeof(tx)-tx_head-1)%sizeof(tx);
    if(n<0 || (unsigned)n>=sizeof(line) || (unsigned)n+1>free) { ++tx_dropped; return; }
    for(int i=0;i<n;++i) { tx[tx_head]=line[i]; tx_head=(tx_head+1)%sizeof(tx); }
    tx[tx_head]='\n'; tx_head=(tx_head+1)%sizeof(tx);
    output_queue_us+=hw_us()-start;
}
static void send_pending(void) {
    while(tx_tail!=tx_head && !XUartPs_IsTransmitFull(UART_BASE)) {
        XUartPs_WriteReg(UART_BASE,XUARTPS_FIFO_OFFSET,(uint8_t)tx[tx_tail]);
        tx_tail=(tx_tail+1)%sizeof(tx);
    }
}
void hw_pause_acquisition(void) {
    if(!paused) { paused_at=hw_us(); emit("G3 PAUSED %llu",(unsigned long long)paused_at); }
    paused=1;
    /* Finish the mailbox transaction, discarding this sample explicitly. */
    uint64_t start=hw_us();
    while(pending && hw_read(G_ADDR_IMU+4)!=sequence && hw_us()-start<300000) send_pending();
    if(pending && hw_read(G_ADDR_IMU+4)!=sequence) { ++failed_reads; acquisition_fault=1; }
    else if(pending) ++discarded_requests;
    pending=0;
}
void hw_reset_pipeline(void) {
    emit("G3 WINDOW_RESET %u %u",pipeline.count,ready_window);
    unsigned filter=dfx_state()==G_READY?dfx_profile():pipeline.filter.filter,n=pipeline.n;
    ++stream_epoch;
    g_pipeline_reset(&pipeline,filter,n); ready_window=0; inference_busy=0;
    have_replay=0; schedule_remainder=0; paused=source_live && (acquisition_fault || (!capture && shot_state!=SHOT_RECORDING)); next_request=hw_us();
    if(paused_at && !paused) {
        emit("G3 GAP %llu %llu %lu",(unsigned long long)paused_at,(unsigned long long)next_request,(unsigned long)discarded_requests);
        paused_at=0;
    }
}
static void abort_shot(const char *reason) {
    if(shot_state==SHOT_WAITING) return;
    hw_pause_acquisition(); ready_window=0; suppress_result=inference_busy; ++stream_epoch;
    shot_state=SHOT_WAITING;
    emit("G3 SHOT_ERROR %lu %s %lu",(unsigned long)shot_id,reason,(unsigned long)pipeline.samples);
    if(switch_at) { emit("G3 SUPERSEDED %lu",(unsigned long)switch_id); switch_at=0; }
}
static void feed(const int16_t raw[6],uint64_t timestamp) {
    ++processed_frames;
    if(pipeline.samples && (timestamp<=last_sample_at || timestamp-last_sample_at>1500000/G_SAMPLE_HZ)) {
        if(shot_state==SHOT_RECORDING) { abort_shot("DISCONTINUITY"); return; }
        unsigned f=pipeline.filter.filter,n=pipeline.n;
        g_pipeline_reset(&pipeline,f,n); ready_window=0; ++stream_epoch;
        emit("G3 DISCONTINUITY TIME %llu",(unsigned long long)(timestamp-last_sample_at));
    }
    uint64_t start=hw_us(); last_sample_at=timestamp;
    int32_t filtered[6]; int16_t normalized[6];
    g_filter_frame(&pipeline.filter,raw,filtered); filter_us+=hw_us()-start;
    start=hw_us(); g_normalize(&pipeline.filter,filtered,normalized); normalize_us+=hw_us()-start;
    start=hw_us(); int ready=g_pipeline_feed_normalized(&pipeline,normalized); window_us+=hw_us()-start;
    if(ready) {
        ++window_sequence; window_end_at=timestamp;
        if(ready_window) ++pipeline.skipped_windows;
        start=hw_us(); g_snapshot(&pipeline,pending_window); snapshot_us+=hw_us()-start;
        ready_window=1;
        if(shot_state==SHOT_RECORDING) {
            hw_pause_acquisition(); shot_state=SHOT_INFERENCE;
            emit("G3 PROCESSING %lu",(unsigned long)shot_id);
        }
    }
}
static void imu_diagnostics(void) {
    uint32_t done=hw_read(G_ADDR_IMU+4),status=hw_read(G_ADDR_IMU+8),who=hw_read(G_ADDR_IMU+12);
    uint32_t d[IMU_DIAGNOSTIC_WORDS];
    if(status==0x80000001U) return;
    for(unsigned i=0;i<IMU_DIAGNOSTIC_WORDS;++i) d[i]=hw_read(G_ADDR_IMU+IMU_DIAGNOSTIC_OFFSET+4*i);
    if(d[0]!=IMU_DIAGNOSTIC_VERSION || hw_read(G_ADDR_IMU+8)!=status || hw_read(G_ADDR_IMU+4)!=done || d[10]!=done) return;
    emit("G3 IMU %lu %08lx %08lx %02lx %04lx %04lx %02lx %02lx %02lx %02lx %02lx %lu %lu",
         (unsigned long)done,(unsigned long)d[0],(unsigned long)status,(unsigned long)who,
         (unsigned long)d[1],(unsigned long)d[2],(unsigned long)d[3],(unsigned long)d[4],
         (unsigned long)d[5],(unsigned long)d[6],(unsigned long)d[7],(unsigned long)d[8],(unsigned long)d[9]);
}
void hw_service_acquisition(void) {
    if(!source_live || paused) return;
    uint64_t now=hw_us();
    if(shot_state==SHOT_RECORDING && now-shot_started_at>8000000) { abort_shot("TIMEOUT"); return; }
    if(pending) {
        if(hw_read(G_ADDR_IMU+4)==sequence) {
            uint32_t status=hw_read(G_ADDR_IMU+8); pending=0;
            if(status!=IMU_SUCCESS || hw_read(G_ADDR_IMU+IMU_DIAGNOSTIC_OFFSET)!=IMU_DIAGNOSTIC_VERSION) {
                ++failed_reads;
                if(!imu_reported || now-imu_report_at>=1000000) {
                    imu_reported=1; imu_report_at=now;
                    uint32_t version=hw_read(G_ADDR_IMU+IMU_DIAGNOSTIC_OFFSET);
                    if(version!=IMU_DIAGNOSTIC_VERSION) emit("G3 ERROR IMU_VERSION %08lx",(unsigned long)version);
                    else emit("G3 ERROR IMU_STATUS %lu",(unsigned long)status);
                    imu_diagnostics();
                }
                if(shot_state==SHOT_RECORDING) abort_shot("IMU_ERROR");
            }
            else {
                int16_t raw[6]; for(unsigned c=0;c<6;++c) raw[c]=(int16_t)hw_read(G_ADDR_IMU+16+c*4);
                if(capture) emit("%lu,%d,%d,%d,%d,%d,%d",(unsigned long)sequence,
                                 raw[0],raw[1],raw[2],raw[3],raw[4],raw[5]);
                else feed(raw,now);
            }
        } else if(now-requested_at>300000) {
            ++failed_reads; paused=1; acquisition_fault=1; emit("G3 ERROR IMU_TIMEOUT");
            if(shot_state==SHOT_RECORDING) abort_shot("IMU_TIMEOUT");
        }
    }
    if(!pending && !paused && now>=next_request) {
        /* Fractional scheduling is rounded to microseconds; actual timestamps are retained. */
        uint64_t interval=1000000/G_SAMPLE_HZ;
        if(now-next_request>=interval) { missed_deadlines+=(uint32_t)((now-next_request)/interval); next_request=now; }
        if(hw_read(G_ADDR_IMU+40)!=0x41535331U) return;
        sequence=hw_read(G_ADDR_IMU+4)+1; hw_write(G_ADDR_IMU,sequence);
        requested_at=now; next_request+=interval; schedule_remainder+=1000000%G_SAMPLE_HZ;
        if(schedule_remainder>=G_SAMPLE_HZ) { ++next_request; schedule_remainder-=G_SAMPLE_HZ; }
        pending=1;
    }
}
static void poll_inference(void) {
    if(inference_busy) {
        uint32_t prediction,status,spikes; int32_t scores[G_CLASSES];
        int result=dfx_poll(&prediction,scores,&status,&spikes);
        if(result<0) {
            inference_busy=0;
            if(shot_state==SHOT_INFERENCE) abort_shot("INFERENCE_FAILED");
            else if(!suppress_result) emit("G3 ERROR INFERENCE_FAILED");
            suppress_result=0;
        }
        else if(result>0) {
            inference_busy=0; uint64_t now=hw_us();
            if(suppress_result || active_epoch!=stream_epoch) { suppress_result=0; return; }
            char score_text[G_CLASSES*14+1]; size_t score_used=0;
            for(unsigned c=0;c<G_CLASSES;++c)
                score_used+=(size_t)snprintf(score_text+score_used,sizeof(score_text)-score_used," %ld",(long)scores[c]);
            emit("G3 RESULT %u %u %lu %llu %lu %s %lu %lu %lu%s %u %lu",
                dfx_model(),pipeline.filter.filter,(unsigned long)active_window_sequence,
                (unsigned long long)active_window_end_at,(unsigned long)prediction,g_classes[prediction],
                (unsigned long)dfx_inference_us(),(unsigned long)spikes,(unsigned long)status,
                score_text,G_PLACEHOLDER,
                (unsigned long)dfx_transfer_us());
            if(shot_state==SHOT_INFERENCE && active_shot_id==shot_id) {
                shot_state=SHOT_WAITING;
                emit("G3 SHOT_DONE %lu %lu %llu %llu %llu",(unsigned long)shot_id,
                     (unsigned long)active_window_sequence,(unsigned long long)shot_started_at,
                     (unsigned long long)active_window_end_at,(unsigned long long)now);
            }
            if(switch_at) { emit("G3 RESUMED %lu %llu",(unsigned long)switch_id,(unsigned long long)(now-switch_at)); switch_at=0; }
        }
    }
    if(ready_window && !inference_busy && !finishing && !capture && dfx_state()==G_READY) {
        active_window_sequence=window_sequence; active_window_end_at=window_end_at;
        active_epoch=stream_epoch; active_shot_id=shot_state==SHOT_INFERENCE?shot_id:0;
        if(dfx_begin(pending_window,pipeline.n)) {
            ready_window=0;
            if(shot_state==SHOT_INFERENCE) abort_shot("START_FAILED");
            else emit("G3 ERROR START_FAILED");
        }
        else { ready_window=0; inference_busy=1; }
    }
}
static int finish_inference(void) {
    finishing=1;
    while(inference_busy && dfx_state()==G_READY) { hw_service_acquisition(); poll_inference(); send_pending(); }
    finishing=0;
    return dfx_state()==G_FAILED?-1:0;
}
static void command(char *line) {
    unsigned n; char extra;
    if(!strcmp(line,"G3 CANCEL")) {
        abort_shot("CANCELLED"); suppress_result=inference_busy;
        if(switch_at) { emit("G3 SUPERSEDED %lu",(unsigned long)switch_id); switch_at=0; }
        hw_pause_acquisition(); ready_window=0;
        finish_inference(); suppress_result=0; capture=0; source_live=0;
        emit("G3 OK CANCEL"); return;
    }
    if((shot_state!=SHOT_WAITING || inference_busy) && strcmp(line,"G3 STATUS")) {
        emit("G3 ERROR BUSY"); return;
    }
    if(!strcmp(line,"G3 CAPTURE ON") || !strcmp(line,"G3 CAPTURE OFF")) {
        if(finish_inference()) { emit("G3 ERROR FAILED"); return; }
        hw_pause_acquisition(); capture=!strcmp(line+11,"ON");
        if(capture) source_live=1;
        hw_reset_pipeline(); emit("G3 OK CAPTURE %u",capture); return;
    }
    if(!strcmp(line,"G3 STATUS")) {
        emit("G3 STATUS %u %u %u %u %lu %lu %lu %lu %lu %lu %lu %lu %u %u %u %lu",
            dfx_model(),dfx_state(),pipeline.filter.filter,pipeline.n,
            (unsigned long)pipeline.samples,(unsigned long)pipeline.skipped_windows,
            (unsigned long)failed_reads,(unsigned long)missed_deadlines,(unsigned long)tx_dropped,
            (unsigned long)replay_gaps,(unsigned long)pipeline.filter.clips,
            (unsigned long)pipeline.filter.norm_clips,G_PLACEHOLDER,paused,acquisition_fault,(unsigned long)discarded_requests);
        emit("G3 COST %lu %llu %llu %llu %llu %llu",(unsigned long)processed_frames,(unsigned long long)filter_us,
             (unsigned long long)normalize_us,(unsigned long long)window_us,
             (unsigned long long)snapshot_us,(unsigned long long)output_queue_us);
        emit("G3 SHOT_STATE %lu %u %lu",(unsigned long)shot_id,shot_state,(unsigned long)pipeline.samples);
        emit("G3 ABI 47330001 profiles=raw,fir,iir default=iir triggered=364");
        imu_diagnostics();
        emit("G3 OK STATUS"); return;
    }
    unsigned model=0,profile=3; char model_name[8],filter_name[8];
    int record=sscanf(line,"G3 RECORD %7s %7s %c",model_name,filter_name,&extra)==2;
    if(record || sscanf(line,"G3 SELECT %7s %7s %c",model_name,filter_name,&extra)==2) {
        model=!strcmp(model_name,"CNN")?1:!strcmp(model_name,"SNN")?2:0;
        profile=!strcmp(filter_name,"RAW")?0:!strcmp(filter_name,"FIR")?1:!strcmp(filter_name,"IIR")?2:3;
    } else if(!strcmp(line,"G3 MODE CNN") || !strcmp(line,"G3 MODE SNN")) {
        model=line[8]=='C'?1:2; profile=pipeline.filter.filter;
    } else if(!strncmp(line,"G3 FILTER ",10)) {
        model=dfx_model()?dfx_model():1;
        profile=!strcmp(line+10,"RAW")?0:!strcmp(line+10,"FIR")?1:!strcmp(line+10,"IIR")?2:3;
    }
    if(model && profile<3) {
        uint64_t selection_requested_at=hw_us();
        if(record && acquisition_fault) { emit("G3 ERROR ACQUISITION_FAULT"); return; }
        if(finish_inference()) { emit("G3 ERROR FAILED"); return; }
        unsigned changed=dfx_state()!=G_READY || dfx_model()!=model || dfx_profile()!=profile;
        if(record) { shot_state=SHOT_PREPARING; hw_pause_acquisition(); }
        if(changed) {
            if(switch_at) emit("G3 SUPERSEDED %lu",(unsigned long)switch_id);
            switch_at=selection_requested_at; ++switch_id; capture=0;
            uint32_t elapsed;
            if(dfx_configure(model,profile,&elapsed)) {
                switch_at=0; shot_state=SHOT_WAITING; emit("G3 ERROR SWITCH_FAILED"); return;
            }
            emit("G3 SWITCH %lu %u %u %lu %lu %lu %lu",(unsigned long)switch_id,model,profile,
                 (unsigned long)elapsed,(unsigned long)dfx_pcap_us(),(unsigned long)dfx_weight_us(),(unsigned long)dfx_init_us());
        }
        if(record) {
            capture=0; source_live=1; pipeline.n=G_DEFAULT_SAMPLES; hw_reset_pipeline();
            ++shot_id; shot_started_at=hw_us(); next_request=shot_started_at;
            shot_state=SHOT_RECORDING; paused=0; suppress_result=0;
            if(paused_at) {
                emit("G3 GAP %llu %llu %lu",(unsigned long long)paused_at,
                     (unsigned long long)shot_started_at,(unsigned long)discarded_requests);
                paused_at=0;
            }
            emit("G3 RECORDING %lu %u %u %u %llu",(unsigned long)shot_id,pipeline.n,model,profile,(unsigned long long)shot_started_at);
            emit("G3 OK RECORD %lu",(unsigned long)shot_id);
        } else emit("G3 OK %s %u %u %lu",line+3,model,profile,(unsigned long)(changed?switch_id:0));
        return;
    }
    if(!strcmp(line,"G3 SOURCE LIVE")) { emit("G3 ERROR USE_RECORD"); return; }
    if(!strcmp(line,"G3 SOURCE REPLAY")) {
        if(finish_inference()) { emit("G3 ERROR FAILED"); return; }
        hw_pause_acquisition(); source_live=!strcmp(line+10,"LIVE"); hw_reset_pipeline(); emit("G3 OK SOURCE"); return;
    }
    if(sscanf(line,"G3 WINDOW %3u %c",&n,&extra)==1 && n>=16 && n<=G_MAX_SAMPLES && !(n&1)) {
        if(!G_PLACEHOLDER && n!=G_DEFAULT_SAMPLES) { emit("G3 ERROR TRAINING_WINDOW_MISMATCH"); return; }
        if(finish_inference()) { emit("G3 ERROR FAILED"); return; }
        hw_pause_acquisition(); pipeline.n=n; hw_reset_pipeline(); emit("G3 OK WINDOW"); return;
    }
    unsigned long long seq,timestamp; int a[6]; int consumed=0;
    if(sscanf(line,"G3 SAMPLE %10llu %19llu %7d %7d %7d %7d %7d %7d %n",&seq,&timestamp,
              a,a+1,a+2,a+3,a+4,a+5,&consumed)==8 && line[consumed]=='\0') {
        if(source_live || paused || capture || seq>UINT32_MAX || timestamp>INT64_MAX || (have_replay && timestamp<last_sample_at)) { emit("G3 ERROR REPLAY_STATE"); return; }
        int16_t raw[6];
        for(unsigned c=0;c<6;++c) {
            if(a[c]<-32768 || a[c]>32767) { emit("G3 ERROR SAMPLE_RANGE"); return; }
            raw[c]=(int16_t)a[c];
        }
        if(have_replay && ((uint32_t)seq!=last_replay_seq+1 || timestamp<=last_sample_at)) {
            ++replay_gaps;
            unsigned f=pipeline.filter.filter,n=pipeline.n;
            g_pipeline_reset(&pipeline,f,n); ready_window=0; ++stream_epoch;
            emit("G3 DISCONTINUITY REPLAY %lu",(unsigned long)seq);
            if((uint32_t)seq<=last_replay_seq || timestamp<=last_sample_at) { emit("G3 ERROR REPLAY_ORDER"); return; }
        }
        last_replay_seq=(uint32_t)seq; have_replay=1; feed(raw,timestamp);
        /* Replay is stop-and-wait: ensure the host receives each resulting prediction before advancing. */
        poll_inference(); finish_inference(); emit("G3 OK SAMPLE"); return;
    }
    emit("G3 ERROR BAD_COMMAND");
}
static void receive(void) {
    static char line[512]; static unsigned size,discard;
    unsigned budget=128;
    while(budget-- && XUartPs_IsReceiveData(UART_BASE)) {
        char ch=(char)XUartPs_ReadReg(UART_BASE,XUARTPS_FIFO_OFFSET);
        if(ch=='\r') continue;
        if(ch=='\n') {
            if(discard) emit("G3 ERROR LINE_TOO_LONG");
            else { line[size]=0; command(line); }
            size=0; discard=0;
        } else if(size+1<sizeof(line) && !discard && ch>=32 && ch<127) line[size++]=ch;
        else discard=1;
    }
}
int main(void) {
    Xil_DCacheDisable();
    XilSleepTimer_Init(&TimerInst);
    Xil_Out32(0xf8f00208U,(Xil_In32(0xf8f00208U)&~0xff00U)|1U); usleep(1);
    XUartPs_Config *cfg=XUartPs_LookupConfig(UART_BASE);
    if(!cfg || XUartPs_CfgInitialize(&uart,cfg,cfg->BaseAddress)!=0 || XUartPs_SetBaudRate(&uart,115200)!=0) return 1;
    XUartPs_SetOperMode(&uart,XUARTPS_OPER_MODE_NORMAL);
    hw_write(G_ADDR_TIMING_GPIO+4,0);
    g_pipeline_reset(&pipeline,G_FILTER_CONDITION,G_DEFAULT_SAMPLES);
    emit("G3 BOOT placeholder=%u classes=circle,square,triangle,line,idle profiles=raw,fir,iir default=iir abi=47330001",G_PLACEHOLDER);
    emit("G3 INFO Record using G3 RECORD CNN IIR");
    for(;;) { send_pending(); hw_service_acquisition(); poll_inference(); receive(); }
}
