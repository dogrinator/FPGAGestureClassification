-- CPU owns REQUEST; completion publishes a coherent sample and diagnostics.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity BRAM_write is
    generic (TIMEOUT_CYCLES : positive := 20000000);
    port (
        clk, rst : in std_logic;
        data_in : in std_logic_vector(7 downto 0);
        spi_command : in std_logic_vector(15 downto 0);
        data_ready, spi_ready : in std_logic;
        bram_dout : in std_logic_vector(31 downto 0);
        bram_addr, bram_din : out std_logic_vector(31 downto 0);
        bram_en : out std_logic;
        bram_we : out std_logic_vector(3 downto 0);
        spi_en : out std_logic;
        sensor_addr : out std_logic_vector(7 downto 0)
    );
end BRAM_write;

architecture rtl of BRAM_write is
    type state_t is (init_done, init_status, init_magic, poll_request, poll_wait1,
        poll_wait2, poll_capture, mark_busy, prepare_read, start_read, wait_byte,
        advance_address, write_axis, write_identity, write_diagnostics, write_status, write_done);
    type addresses_t is array(0 to 16) of std_logic_vector(7 downto 0);
    constant addresses : addresses_t := (x"0F", x"10", x"11", x"12", x"1E",
        x"28", x"29", x"2A", x"2B", x"2C", x"2D", x"22", x"23", x"24", x"25", x"26", x"27");
    type words_t is array(0 to 10) of std_logic_vector(31 downto 0);
    signal diagnostics : words_t := (others => (others => '0'));
    signal state : state_t := init_done;
    signal completed, request_id, request_candidate : std_logic_vector(31 downto 0) := (others => '0');
    signal result_status : std_logic_vector(31 downto 0) := x"80000002";
    signal whoami, low_byte, address_reg : std_logic_vector(7 downto 0) := (others => '0');
    signal axis_word : std_logic_vector(31 downto 0) := (others => '0');
    signal axis_address : natural range 16 to 36 := 16;
    signal register_index : natural range 0 to 16 := 0;
    signal diagnostic_index : natural range 0 to 10 := 0;
    signal timeout_count : natural range 0 to TIMEOUT_CYCLES := 0;
    signal configuration_bad : std_logic := '0';
    function active(s:state_t) return boolean is
    begin
        return s=prepare_read or s=start_read or s=wait_byte or s=advance_address or s=write_axis;
    end;
begin
    sensor_addr <= address_reg;
    process(all)
    begin
        bram_addr <= (others => '0'); bram_din <= (others => '0');
        bram_en <= '0'; bram_we <= "0000"; spi_en <= '0';
        case state is
            when init_done => bram_addr <= x"00000004"; bram_en <= '1'; bram_we <= "1111";
            when init_status =>
                bram_addr <= x"00000008"; bram_din <= x"80000000"; bram_en <= '1'; bram_we <= "1111";
            when init_magic =>
                bram_addr <= x"00000028"; bram_din <= x"41535331"; bram_en <= '1'; bram_we <= "1111";
            when poll_request | poll_wait1 | poll_wait2 | poll_capture => bram_en <= '1';
            when mark_busy =>
                bram_addr <= x"00000008"; bram_din <= x"80000001"; bram_en <= '1'; bram_we <= "1111";
            when start_read => spi_en <= spi_ready;
            when write_axis =>
                bram_addr <= std_logic_vector(to_unsigned(axis_address,32)); bram_din <= axis_word;
                bram_en <= '1'; bram_we <= "1111";
            when write_identity =>
                bram_addr <= x"0000000C"; bram_din <= x"000000" & whoami;
                bram_en <= '1'; bram_we <= "1111";
            when write_diagnostics =>
                bram_addr <= std_logic_vector(to_unsigned(44+diagnostic_index*4,32));
                bram_din <= diagnostics(diagnostic_index); bram_en <= '1'; bram_we <= "1111";
            when write_status =>
                bram_addr <= x"00000008"; bram_din <= result_status; bram_en <= '1'; bram_we <= "1111";
            when write_done =>
                bram_addr <= x"00000004"; bram_din <= request_id; bram_en <= '1'; bram_we <= "1111";
            when others => null;
        end case;
        if rst='1' then bram_en <= '0'; bram_we <= "0000"; spi_en <= '0'; end if;
    end process;
    process(clk)
        variable number : natural;
    begin
        if rising_edge(clk) then
            if rst='1' then
                state <= init_done; completed <= (others=>'0'); request_id <= (others=>'0');
                request_candidate <= (others=>'0'); result_status <= x"80000002";
                whoami <= (others=>'0'); low_byte <= (others=>'0'); address_reg <= (others=>'0');
                axis_word <= (others=>'0'); axis_address <= 16; register_index <= 0;
                diagnostic_index <= 0; timeout_count <= 0; configuration_bad <= '0';
                diagnostics <= (others=>(others=>'0'));
            else
                if active(state) and timeout_count<TIMEOUT_CYCLES then timeout_count <= timeout_count+1; end if;
                case state is
                    when init_done => state <= init_status;
                    when init_status => state <= init_magic;
                    when init_magic => state <= poll_request;
                    when poll_request => state <= poll_wait1;
                    when poll_wait1 => state <= poll_wait2;
                    when poll_wait2 => state <= poll_capture;
                    when poll_capture =>
                        if bram_dout=completed then request_candidate <= completed; state <= poll_request;
                        elsif bram_dout/=request_candidate then request_candidate <= bram_dout; state <= poll_request;
                        else
                            request_id <= bram_dout; result_status <= x"80000002"; whoami <= (others=>'0');
                            timeout_count <= 0; register_index <= 0; configuration_bad <= '0';
                            diagnostics <= (others=>(others=>'0'));
                            diagnostics(0) <= x"494D5532"; diagnostics(10) <= bram_dout;
                            state <= mark_busy;
                        end if;
                    when mark_busy => state <= prepare_read;
                    when prepare_read => address_reg <= addresses(register_index); state <= start_read;
                    when start_read => if spi_ready='1' then state <= wait_byte; end if;
                    when wait_byte =>
                        if data_ready='1' then
                            diagnostics(2) <= x"0000" & spi_command;
                            diagnostics(3) <= x"000000" & data_in;
                            if register_index=0 then
                                diagnostics(1) <= x"0000" & spi_command;
                                diagnostics(9)(0) <= '1'; whoami <= data_in;
                                if data_in/=x"6C" then
                                    result_status <= x"80000006"; diagnostics(8) <= x"00000001"; state <= write_identity;
                                else state <= advance_address; end if;
                            elsif register_index<=3 then
                                diagnostics(register_index+4) <= x"000000" & data_in;
                                diagnostics(9)(register_index) <= '1';
                                if (register_index<3 and data_in/=x"40") or (register_index=3 and data_in/=x"44") then
                                    configuration_bad <= '1';
                                end if;
                                if register_index=3 and (configuration_bad='1' or data_in/=x"44") then
                                    result_status <= x"80000012"; diagnostics(8) <= x"00000002"; state <= write_identity;
                                else state <= advance_address; end if;
                            elsif register_index=4 then
                                diagnostics(4) <= x"000000" & data_in; diagnostics(9)(4) <= '1';
                                if data_in(1 downto 0)="11" then state <= advance_address;
                                else state <= prepare_read; end if;
                            else
                                number := to_integer(unsigned(address_reg));
                                if number mod 2=0 then low_byte <= data_in; state <= advance_address;
                                else
                                    axis_word <= std_logic_vector(resize(signed(std_logic_vector'(data_in & low_byte)),32));
                                    if register_index<=10 then axis_address <= 16+((register_index-6)/2)*4;
                                    else axis_address <= 28+((register_index-12)/2)*4; end if;
                                    state <= write_axis;
                                end if;
                            end if;
                        end if;
                    when advance_address => register_index <= register_index+1; state <= prepare_read;
                    when write_axis =>
                        if register_index=16 then state <= write_identity; else state <= advance_address; end if;
                    when write_identity => diagnostic_index <= 0; state <= write_diagnostics;
                    when write_diagnostics =>
                        if diagnostic_index=10 then state <= write_status; else diagnostic_index <= diagnostic_index+1; end if;
                    when write_status => state <= write_done;
                    when write_done => completed <= request_id; state <= poll_request;
                end case;
                if timeout_count=TIMEOUT_CYCLES and active(state) then
                    result_status <= x"8000000A";
                    if register_index=4 then diagnostics(8) <= x"00000003";
                    else diagnostics(8) <= x"00000004"; end if;
                    state <= write_identity;
                end if;
            end if;
        end if;
    end process;
end rtl;
