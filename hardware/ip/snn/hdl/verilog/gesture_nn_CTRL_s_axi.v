// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2026.1 (64-bit)
// Tool Version Limit: 2026.06
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2026 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
`timescale 1ns/1ps
(* DowngradeIPIdentifiedWarnings="yes" *) module gesture_nn_CTRL_s_axi
#(parameter
    C_S_AXI_ADDR_WIDTH = 8,
    C_S_AXI_DATA_WIDTH = 32
)(
    input  wire                          ACLK,
    input  wire                          ARESET,
    input  wire                          ACLK_EN,
    input  wire [C_S_AXI_ADDR_WIDTH-1:0] AWADDR,
    input  wire                          AWVALID,
    output wire                          AWREADY,
    input  wire [C_S_AXI_DATA_WIDTH-1:0] WDATA,
    input  wire [C_S_AXI_DATA_WIDTH/8-1:0] WSTRB,
    input  wire                          WVALID,
    output wire                          WREADY,
    output wire [1:0]                    BRESP,
    output wire                          BVALID,
    input  wire                          BREADY,
    input  wire [C_S_AXI_ADDR_WIDTH-1:0] ARADDR,
    input  wire                          ARVALID,
    output wire                          ARREADY,
    output wire [C_S_AXI_DATA_WIDTH-1:0] RDATA,
    output wire [1:0]                    RRESP,
    output wire                          RVALID,
    input  wire                          RREADY,
    output wire                          interrupt,
    output wire [63:0]                   input_r,
    output wire [31:0]                   n_samples,
    input  wire [31:0]                   prediction,
    input  wire                          prediction_ap_vld,
    input  wire [2:0]                    scores_address0,
    input  wire                          scores_ce0,
    input  wire                          scores_we0,
    input  wire [31:0]                   scores_d0,
    input  wire [31:0]                   model_id,
    input  wire                          model_id_ap_vld,
    input  wire [31:0]                   status,
    input  wire                          status_ap_vld,
    input  wire [31:0]                   spike_count,
    input  wire                          spike_count_ap_vld,
    output wire [63:0]                   weights,
    output wire [31:0]                   n_weights,
    input  wire [31:0]                   abi_id,
    input  wire                          abi_id_ap_vld,
    output wire                          ap_start,
    input  wire                          ap_done,
    input  wire                          ap_ready,
    input  wire                          ap_idle
);
//------------------------Address Info-------------------
// Protocol Used: ap_ctrl_hs
//
// 0x00 : Control signals
//        bit 0  - ap_start (Read/Write/COH)
//        bit 1  - ap_done (Read/COR)
//        bit 2  - ap_idle (Read)
//        bit 3  - ap_ready (Read/COR)
//        bit 7  - auto_restart (Read/Write)
//        bit 9  - interrupt (Read)
//        others - reserved
// 0x04 : Global Interrupt Enable Register
//        bit 0  - Global Interrupt Enable (Read/Write)
//        others - reserved
// 0x08 : IP Interrupt Enable Register (Read/Write)
//        bit 0 - enable ap_done interrupt (Read/Write)
//        bit 1 - enable ap_ready interrupt (Read/Write)
//        others - reserved
// 0x0c : IP Interrupt Status Register (Read/TOW)
//        bit 0 - ap_done (Read/TOW)
//        bit 1 - ap_ready (Read/TOW)
//        others - reserved
// 0x10 : Data signal of input_r
//        bit 31~0 - input_r[31:0] (Read/Write)
// 0x14 : Data signal of input_r
//        bit 31~0 - input_r[63:32] (Read/Write)
// 0x18 : reserved
// 0x1c : Data signal of n_samples
//        bit 31~0 - n_samples[31:0] (Read/Write)
// 0x20 : reserved
// 0x24 : Data signal of prediction
//        bit 31~0 - prediction[31:0] (Read)
// 0x28 : Control signal of prediction
//        bit 0  - prediction_ap_vld (Read/COR)
//        others - reserved
// 0x60 : Data signal of model_id
//        bit 31~0 - model_id[31:0] (Read)
// 0x64 : Control signal of model_id
//        bit 0  - model_id_ap_vld (Read/COR)
//        others - reserved
// 0x70 : Data signal of status
//        bit 31~0 - status[31:0] (Read)
// 0x74 : Control signal of status
//        bit 0  - status_ap_vld (Read/COR)
//        others - reserved
// 0x80 : Data signal of spike_count
//        bit 31~0 - spike_count[31:0] (Read)
// 0x84 : Control signal of spike_count
//        bit 0  - spike_count_ap_vld (Read/COR)
//        others - reserved
// 0x90 : Data signal of weights
//        bit 31~0 - weights[31:0] (Read/Write)
// 0x94 : Data signal of weights
//        bit 31~0 - weights[63:32] (Read/Write)
// 0x98 : reserved
// 0x9c : Data signal of n_weights
//        bit 31~0 - n_weights[31:0] (Read/Write)
// 0xa0 : reserved
// 0xb0 : Data signal of abi_id
//        bit 31~0 - abi_id[31:0] (Read)
// 0xb4 : Control signal of abi_id
//        bit 0  - abi_id_ap_vld (Read/COR)
//        others - reserved
// 0x40 ~
// 0x5f : Memory 'scores' (5 * 32b)
//        Word n : bit [31:0] - scores[n]
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

//------------------------Parameter----------------------
localparam
    ADDR_AP_CTRL            = 8'h00,
    ADDR_GIE                = 8'h04,
    ADDR_IER                = 8'h08,
    ADDR_ISR                = 8'h0c,
    ADDR_INPUT_R_DATA_0     = 8'h10,
    ADDR_INPUT_R_DATA_1     = 8'h14,
    ADDR_INPUT_R_CTRL       = 8'h18,
    ADDR_N_SAMPLES_DATA_0   = 8'h1c,
    ADDR_N_SAMPLES_CTRL     = 8'h20,
    ADDR_PREDICTION_DATA_0  = 8'h24,
    ADDR_PREDICTION_CTRL    = 8'h28,
    ADDR_MODEL_ID_DATA_0    = 8'h60,
    ADDR_MODEL_ID_CTRL      = 8'h64,
    ADDR_STATUS_DATA_0      = 8'h70,
    ADDR_STATUS_CTRL        = 8'h74,
    ADDR_SPIKE_COUNT_DATA_0 = 8'h80,
    ADDR_SPIKE_COUNT_CTRL   = 8'h84,
    ADDR_WEIGHTS_DATA_0     = 8'h90,
    ADDR_WEIGHTS_DATA_1     = 8'h94,
    ADDR_WEIGHTS_CTRL       = 8'h98,
    ADDR_N_WEIGHTS_DATA_0   = 8'h9c,
    ADDR_N_WEIGHTS_CTRL     = 8'ha0,
    ADDR_ABI_ID_DATA_0      = 8'hb0,
    ADDR_ABI_ID_CTRL        = 8'hb4,
    ADDR_SCORES_BASE        = 8'h40,
    ADDR_SCORES_HIGH        = 8'h5f,
    WRIDLE                  = 2'd0,
    WRDATA                  = 2'd1,
    WRRESP                  = 2'd2,
    WRRESET                 = 2'd3,
    RDIDLE                  = 2'd0,
    RDDATA                  = 2'd1,
    RDRESET                 = 2'd2,
    ADDR_BITS                = 8;

//------------------------Local signal-------------------
    reg  [1:0]                    wstate = WRRESET;
    reg  [1:0]                    wnext;
    reg  [ADDR_BITS-1:0]          waddr;
    wire [C_S_AXI_DATA_WIDTH-1:0] wmask;
    wire                          aw_hs;
    wire                          w_hs;
    reg  [1:0]                    rstate = RDRESET;
    reg  [1:0]                    rnext;
    reg  [C_S_AXI_DATA_WIDTH-1:0] rdata;
    wire                          ar_hs;
    wire [ADDR_BITS-1:0]          raddr;
    // internal registers
    reg                           int_ap_idle = 1'b0;
    reg                           int_ap_ready = 1'b0;
    wire                          task_ap_ready;
    reg                           int_ap_done = 1'b0;
    wire                          task_ap_done;
    reg                           int_task_ap_done = 1'b0;
    reg                           int_ap_start = 1'b0;
    reg                           int_interrupt = 1'b0;
    reg                           int_auto_restart = 1'b0;
    reg                           auto_restart_status = 1'b0;
    wire                          auto_restart_done;
    reg                           int_gie = 1'b0;
    reg  [1:0]                    int_ier = 2'b0;
    reg  [1:0]                    int_isr = 2'b0;
    reg  [63:0]                   int_input_r = 'b0;
    reg  [31:0]                   int_n_samples = 'b0;
    reg                           int_prediction_ap_vld;
    reg  [31:0]                   int_prediction = 'b0;
    reg                           int_model_id_ap_vld;
    reg  [31:0]                   int_model_id = 'b0;
    reg                           int_status_ap_vld;
    reg  [31:0]                   int_status = 'b0;
    reg                           int_spike_count_ap_vld;
    reg  [31:0]                   int_spike_count = 'b0;
    reg  [63:0]                   int_weights = 'b0;
    reg  [31:0]                   int_n_weights = 'b0;
    reg                           int_abi_id_ap_vld;
    reg  [31:0]                   int_abi_id = 'b0;
    // memory signals
    wire [2:0]                    int_scores_address0;
    wire                          int_scores_ce0;
    wire [3:0]                    int_scores_be0;
    wire [31:0]                   int_scores_d0;
    wire [2:0]                    int_scores_address1;
    wire                          int_scores_ce1;
    wire [31:0]                   int_scores_q1;
    reg                           int_scores_read;
    reg                           int_scores_write;

//------------------------Instantiation------------------
// int_scores
gesture_nn_CTRL_s_axi_ram #(
    .MEM_STYLE  ( "auto" ),
    .MEM_TYPE   ( "S2P" ),
    .BYTE_WIDTH ( 8 ),
    .WIDTH      ( 32 ),
    .BYTES      ( 4 ),
    .DEPTH      ( 5 )
) int_scores (
    .clk0       ( ACLK ),
    .address0   ( int_scores_address0 ),
    .ce0        ( int_scores_ce0 ),
    .we0        ( int_scores_be0 ),
    .d0         ( int_scores_d0 ),
    .q0         (  ),
    .clk1       ( ACLK ),
    .address1   ( int_scores_address1 ),
    .ce1        ( int_scores_ce1 ),
    .we1        ( {4{1'b0}} ),
    .d1         ( {32{1'b0}} ),
    .q1         ( int_scores_q1 )
);


//------------------------AXI write fsm------------------
assign AWREADY = (wstate == WRIDLE);
assign WREADY  = (wstate == WRDATA) && (!ar_hs);
assign BVALID  = (wstate == WRRESP);
assign BRESP   = 2'b00;  // OKAY
assign wmask   = { {8{WSTRB[3]}}, {8{WSTRB[2]}}, {8{WSTRB[1]}}, {8{WSTRB[0]}} };
assign aw_hs   = AWVALID & AWREADY;
assign w_hs    = WVALID & WREADY;

// wstate
always @(posedge ACLK) begin
    if (ARESET)
        wstate <= WRRESET;
    else if (ACLK_EN)
        wstate <= wnext;
end

// wnext
always @(*) begin
    case (wstate)
        WRIDLE:
            if (AWVALID)
                wnext = WRDATA;
            else
                wnext = WRIDLE;
        WRDATA:
            if (w_hs)
                wnext = WRRESP;
            else
                wnext = WRDATA;
        WRRESP:
            if (BREADY & BVALID)
                wnext = WRIDLE;
            else
                wnext = WRRESP;
        default:
            wnext = WRIDLE;
    endcase
end

// waddr
always @(posedge ACLK) begin
    if (ACLK_EN) begin
        if (aw_hs)
            waddr <= {AWADDR[ADDR_BITS-1:2], {2{1'b0}}};
    end
end

//------------------------AXI read fsm-------------------
assign ARREADY = (rstate == RDIDLE);
assign RDATA   = rdata;
assign RRESP   = 2'b00;  // OKAY
assign RVALID  = (rstate == RDDATA) & !int_scores_read;
assign ar_hs   = ARVALID & ARREADY;
assign raddr   = ARADDR[ADDR_BITS-1:0];

// rstate
always @(posedge ACLK) begin
    if (ARESET)
        rstate <= RDRESET;
    else if (ACLK_EN)
        rstate <= rnext;
end

// rnext
always @(*) begin
    case (rstate)
        RDIDLE:
            if (ARVALID)
                rnext = RDDATA;
            else
                rnext = RDIDLE;
        RDDATA:
            if (RREADY & RVALID)
                rnext = RDIDLE;
            else
                rnext = RDDATA;
        default:
            rnext = RDIDLE;
    endcase
end

// rdata
always @(posedge ACLK) begin
    if (ACLK_EN) begin
        if (ar_hs) begin
            rdata <= 'b0;
            case (raddr)
                ADDR_AP_CTRL: begin
                    rdata[0] <= int_ap_start;
                    rdata[1] <= int_task_ap_done;
                    rdata[2] <= int_ap_idle;
                    rdata[3] <= int_ap_ready;
                    rdata[7] <= int_auto_restart;
                    rdata[9] <= int_interrupt;
                end
                ADDR_GIE: begin
                    rdata <= int_gie;
                end
                ADDR_IER: begin
                    rdata <= int_ier;
                end
                ADDR_ISR: begin
                    rdata <= int_isr;
                end
                ADDR_INPUT_R_DATA_0: begin
                    rdata <= int_input_r[31:0];
                end
                ADDR_INPUT_R_DATA_1: begin
                    rdata <= int_input_r[63:32];
                end
                ADDR_N_SAMPLES_DATA_0: begin
                    rdata <= int_n_samples[31:0];
                end
                ADDR_PREDICTION_DATA_0: begin
                    rdata <= int_prediction[31:0];
                end
                ADDR_PREDICTION_CTRL: begin
                    rdata[0] <= int_prediction_ap_vld;
                end
                ADDR_MODEL_ID_DATA_0: begin
                    rdata <= int_model_id[31:0];
                end
                ADDR_MODEL_ID_CTRL: begin
                    rdata[0] <= int_model_id_ap_vld;
                end
                ADDR_STATUS_DATA_0: begin
                    rdata <= int_status[31:0];
                end
                ADDR_STATUS_CTRL: begin
                    rdata[0] <= int_status_ap_vld;
                end
                ADDR_SPIKE_COUNT_DATA_0: begin
                    rdata <= int_spike_count[31:0];
                end
                ADDR_SPIKE_COUNT_CTRL: begin
                    rdata[0] <= int_spike_count_ap_vld;
                end
                ADDR_WEIGHTS_DATA_0: begin
                    rdata <= int_weights[31:0];
                end
                ADDR_WEIGHTS_DATA_1: begin
                    rdata <= int_weights[63:32];
                end
                ADDR_N_WEIGHTS_DATA_0: begin
                    rdata <= int_n_weights[31:0];
                end
                ADDR_ABI_ID_DATA_0: begin
                    rdata <= int_abi_id[31:0];
                end
                ADDR_ABI_ID_CTRL: begin
                    rdata[0] <= int_abi_id_ap_vld;
                end
            endcase
        end
        else if (int_scores_read) begin
            rdata <= int_scores_q1;
        end
    end
end


//------------------------Register logic-----------------
assign interrupt         = int_interrupt;
assign ap_start          = int_ap_start;
assign task_ap_done      = (ap_done && !auto_restart_status) || auto_restart_done;
assign task_ap_ready     = ap_ready && !int_auto_restart;
assign auto_restart_done = auto_restart_status && (ap_idle && !int_ap_idle);
assign input_r           = int_input_r;
assign n_samples         = int_n_samples;
assign weights           = int_weights;
assign n_weights         = int_n_weights;
// int_interrupt
always @(posedge ACLK) begin
    if (ARESET)
        int_interrupt <= 1'b0;
    else if (ACLK_EN) begin
        if (int_gie && (|int_isr))
            int_interrupt <= 1'b1;
        else
            int_interrupt <= 1'b0;
    end
end

// int_ap_start
always @(posedge ACLK) begin
    if (ARESET)
        int_ap_start <= 1'b0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_AP_CTRL && WSTRB[0] && WDATA[0])
            int_ap_start <= 1'b1;
        else if (ap_ready)
            int_ap_start <= int_auto_restart; // clear on handshake/auto restart
    end
end

// int_ap_done
always @(posedge ACLK) begin
    if (ARESET)
        int_ap_done <= 1'b0;
    else if (ACLK_EN) begin
            int_ap_done <= ap_done;
    end
end

// int_task_ap_done
always @(posedge ACLK) begin
    if (ARESET)
        int_task_ap_done <= 1'b0;
    else if (ACLK_EN) begin
        if (task_ap_done)
            int_task_ap_done <= 1'b1;
        else if (ar_hs && raddr == ADDR_AP_CTRL)
            int_task_ap_done <= 1'b0; // clear on read
    end
end

// int_ap_idle
always @(posedge ACLK) begin
    if (ARESET)
        int_ap_idle <= 1'b0;
    else if (ACLK_EN) begin
            int_ap_idle <= ap_idle;
    end
end

// int_ap_ready
always @(posedge ACLK) begin
    if (ARESET)
        int_ap_ready <= 1'b0;
    else if (ACLK_EN) begin
        if (task_ap_ready)
            int_ap_ready <= 1'b1;
        else if (ar_hs && raddr == ADDR_AP_CTRL)
            int_ap_ready <= 1'b0;
    end
end

// int_auto_restart
always @(posedge ACLK) begin
    if (ARESET)
        int_auto_restart <= 1'b0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_AP_CTRL && WSTRB[0])
            int_auto_restart <= WDATA[7];
    end
end

// auto_restart_status
always @(posedge ACLK) begin
    if (ARESET)
        auto_restart_status <= 1'b0;
    else if (ACLK_EN) begin
        if (int_auto_restart)
            auto_restart_status <= 1'b1;
        else if (ap_idle)
            auto_restart_status <= 1'b0;
    end
end

// int_gie
always @(posedge ACLK) begin
    if (ARESET)
        int_gie <= 1'b0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_GIE && WSTRB[0])
            int_gie <= WDATA[0];
    end
end

// int_ier
always @(posedge ACLK) begin
    if (ARESET)
        int_ier <= 1'b0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_IER && WSTRB[0])
            int_ier <= WDATA[1:0];
    end
end

// int_isr[0]
always @(posedge ACLK) begin
    if (ARESET)
        int_isr[0] <= 1'b0;
    else if (ACLK_EN) begin
        if (int_ier[0] & ap_done)
            int_isr[0] <= 1'b1;
        else if (w_hs && waddr == ADDR_ISR && WSTRB[0])
            int_isr[0] <= int_isr[0] ^ WDATA[0]; // toggle on write
    end
end

// int_isr[1]
always @(posedge ACLK) begin
    if (ARESET)
        int_isr[1] <= 1'b0;
    else if (ACLK_EN) begin
        if (int_ier[1] & ap_ready)
            int_isr[1] <= 1'b1;
        else if (w_hs && waddr == ADDR_ISR && WSTRB[0])
            int_isr[1] <= int_isr[1] ^ WDATA[1]; // toggle on write
    end
end

// int_input_r[31:0]
always @(posedge ACLK) begin
    if (ARESET)
        int_input_r[31:0] <= 0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_INPUT_R_DATA_0)
            int_input_r[31:0] <= (WDATA[31:0] & wmask) | (int_input_r[31:0] & ~wmask);
    end
end

// int_input_r[63:32]
always @(posedge ACLK) begin
    if (ARESET)
        int_input_r[63:32] <= 0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_INPUT_R_DATA_1)
            int_input_r[63:32] <= (WDATA[31:0] & wmask) | (int_input_r[63:32] & ~wmask);
    end
end

// int_n_samples[31:0]
always @(posedge ACLK) begin
    if (ARESET)
        int_n_samples[31:0] <= 0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_N_SAMPLES_DATA_0)
            int_n_samples[31:0] <= (WDATA[31:0] & wmask) | (int_n_samples[31:0] & ~wmask);
    end
end

// int_prediction
always @(posedge ACLK) begin
    if (ARESET)
        int_prediction <= 0;
    else if (ACLK_EN) begin
        if (prediction_ap_vld)
            int_prediction <= prediction;
    end
end

// int_prediction_ap_vld
always @(posedge ACLK) begin
    if (ARESET)
        int_prediction_ap_vld <= 1'b0;
    else if (ACLK_EN) begin
        if (prediction_ap_vld)
            int_prediction_ap_vld <= 1'b1;
        else if (ar_hs && raddr == ADDR_PREDICTION_CTRL)
            int_prediction_ap_vld <= 1'b0; // clear on read
    end
end

// int_model_id
always @(posedge ACLK) begin
    if (ARESET)
        int_model_id <= 0;
    else if (ACLK_EN) begin
        if (model_id_ap_vld)
            int_model_id <= model_id;
    end
end

// int_model_id_ap_vld
always @(posedge ACLK) begin
    if (ARESET)
        int_model_id_ap_vld <= 1'b0;
    else if (ACLK_EN) begin
        if (model_id_ap_vld)
            int_model_id_ap_vld <= 1'b1;
        else if (ar_hs && raddr == ADDR_MODEL_ID_CTRL)
            int_model_id_ap_vld <= 1'b0; // clear on read
    end
end

// int_status
always @(posedge ACLK) begin
    if (ARESET)
        int_status <= 0;
    else if (ACLK_EN) begin
        if (status_ap_vld)
            int_status <= status;
    end
end

// int_status_ap_vld
always @(posedge ACLK) begin
    if (ARESET)
        int_status_ap_vld <= 1'b0;
    else if (ACLK_EN) begin
        if (status_ap_vld)
            int_status_ap_vld <= 1'b1;
        else if (ar_hs && raddr == ADDR_STATUS_CTRL)
            int_status_ap_vld <= 1'b0; // clear on read
    end
end

// int_spike_count
always @(posedge ACLK) begin
    if (ARESET)
        int_spike_count <= 0;
    else if (ACLK_EN) begin
        if (spike_count_ap_vld)
            int_spike_count <= spike_count;
    end
end

// int_spike_count_ap_vld
always @(posedge ACLK) begin
    if (ARESET)
        int_spike_count_ap_vld <= 1'b0;
    else if (ACLK_EN) begin
        if (spike_count_ap_vld)
            int_spike_count_ap_vld <= 1'b1;
        else if (ar_hs && raddr == ADDR_SPIKE_COUNT_CTRL)
            int_spike_count_ap_vld <= 1'b0; // clear on read
    end
end

// int_weights[31:0]
always @(posedge ACLK) begin
    if (ARESET)
        int_weights[31:0] <= 0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_WEIGHTS_DATA_0)
            int_weights[31:0] <= (WDATA[31:0] & wmask) | (int_weights[31:0] & ~wmask);
    end
end

// int_weights[63:32]
always @(posedge ACLK) begin
    if (ARESET)
        int_weights[63:32] <= 0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_WEIGHTS_DATA_1)
            int_weights[63:32] <= (WDATA[31:0] & wmask) | (int_weights[63:32] & ~wmask);
    end
end

// int_n_weights[31:0]
always @(posedge ACLK) begin
    if (ARESET)
        int_n_weights[31:0] <= 0;
    else if (ACLK_EN) begin
        if (w_hs && waddr == ADDR_N_WEIGHTS_DATA_0)
            int_n_weights[31:0] <= (WDATA[31:0] & wmask) | (int_n_weights[31:0] & ~wmask);
    end
end

// int_abi_id
always @(posedge ACLK) begin
    if (ARESET)
        int_abi_id <= 0;
    else if (ACLK_EN) begin
        if (abi_id_ap_vld)
            int_abi_id <= abi_id;
    end
end

// int_abi_id_ap_vld
always @(posedge ACLK) begin
    if (ARESET)
        int_abi_id_ap_vld <= 1'b0;
    else if (ACLK_EN) begin
        if (abi_id_ap_vld)
            int_abi_id_ap_vld <= 1'b1;
        else if (ar_hs && raddr == ADDR_ABI_ID_CTRL)
            int_abi_id_ap_vld <= 1'b0; // clear on read
    end
end

//synthesis translate_off
always @(posedge ACLK) begin
    if (ACLK_EN) begin
        if (int_gie & ~int_isr[0] & int_ier[0] & ap_done)
            $display ("// Interrupt Monitor : interrupt for ap_done detected @ \"%0t\"", $time);
        if (int_gie & ~int_isr[1] & int_ier[1] & ap_ready)
            $display ("// Interrupt Monitor : interrupt for ap_ready detected @ \"%0t\"", $time);
    end
end
//synthesis translate_on

//------------------------Memory logic-------------------
// scores
assign int_scores_address0 = scores_address0;
assign int_scores_ce0      = scores_ce0;
assign int_scores_be0      = {4{scores_we0}};
assign int_scores_d0       = scores_d0;
assign int_scores_address1 = raddr[4 : 2];
assign int_scores_ce1      = ar_hs;
// int_scores_read
always @(posedge ACLK) begin
    if (ARESET)
        int_scores_read <= 1'b0;
    else if (ACLK_EN) begin
        if (ar_hs && raddr >= ADDR_SCORES_BASE && raddr <= ADDR_SCORES_HIGH)
            int_scores_read <= 1'b1;
        else
            int_scores_read <= 1'b0;
    end
end


endmodule


`timescale 1ns/1ps

(* DowngradeIPIdentifiedWarnings="yes" *)
module gesture_nn_CTRL_s_axi_ram
#(parameter
    MEM_STYLE  = "auto",
    MEM_TYPE   = "S2P",
    BYTE_WIDTH = 8,
    WIDTH  = 32,
    DEPTH  = 256,
    BYTES  = 4,
    AWIDTH = log2(DEPTH)
) (
    input  wire              clk0,
    input  wire [AWIDTH-1:0] address0,
    input  wire              ce0,
    input  wire [BYTES-1:0]  we0,
    input  wire [WIDTH-1:0]  d0,
    output reg  [WIDTH-1:0]  q0,
    input  wire              clk1,
    input  wire [AWIDTH-1:0] address1,
    input  wire              ce1,
    input  wire [BYTES-1:0]  we1,
    input  wire [WIDTH-1:0]  d1,
    output reg  [WIDTH-1:0]  q1
);
//------------------------ Parameters -------------------
localparam
    PORT0 = (MEM_TYPE == "S2P") ? "WO" : ((MEM_TYPE == "2P") ? "RO" : "RW"),
    PORT1 = (MEM_TYPE == "S2P") ? "RO" : "RW";
//------------------------Local signal-------------------
(* ram_style = MEM_STYLE*)
reg  [WIDTH-1:0] mem[0:DEPTH-1];
wire re0, re1;
//------------------------Task and function--------------
function integer log2;
    input integer x;
    integer n, m;
begin
    n = 1;
    m = 2;
    while (m < x) begin
        n = n + 1;
        m = m * 2;
    end
    log2 = n;
end
endfunction
//------------------------Body---------------------------
generate
    if (MEM_STYLE == "hls_ultra" && PORT0 == "RW") begin
        assign re0 = ce0 & ~|we0;
    end else begin
        assign re0 = ce0;
    end
endgenerate

generate
    if (MEM_STYLE == "hls_ultra" && PORT1 == "RW") begin
        assign re1 = ce1 & ~|we1;
    end else begin
        assign re1 = ce1;
    end
endgenerate

// read port 0
generate if (PORT0 != "WO") begin
    always @(posedge clk0) begin
        if (re0) q0 <= mem[address0];
    end
end
endgenerate

// read port 1
generate if (PORT1 != "WO") begin
    always @(posedge clk1) begin
        if (re1) q1 <= mem[address1];
    end
end
endgenerate

integer i;
// write port 0
generate if (PORT0 != "RO") begin
    always @(posedge clk0) begin
        if (ce0)
        for (i = 0; i < BYTES; i = i + 1)
            if (we0[i])
                mem[address0][i*BYTE_WIDTH +: BYTE_WIDTH] <= d0[i*BYTE_WIDTH +: BYTE_WIDTH];
    end
end
endgenerate

// write port 1
generate if (PORT1 != "RO") begin
    always @(posedge clk1) begin
        if (ce1)
        for (i = 0; i < BYTES; i = i + 1)
            if (we1[i])
                mem[address1][i*BYTE_WIDTH +: BYTE_WIDTH] <= d1[i*BYTE_WIDTH +: BYTE_WIDTH];
    end
end
endgenerate

endmodule

