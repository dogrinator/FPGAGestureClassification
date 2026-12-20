-- LSM6DSO32 four-wire SPI, mode 3. One system clock domain.
library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity CTRL is
    generic (
        HALF_PERIOD : positive := 50; -- 100 MHz / (2 * 50) = 1 MHz
        BOOT_CYCLES : positive := 2000000;
        SETTLE_CYCLES : positive := 10000000
    );
    port (
        clk, rst, en : in std_logic;
        addr1 : in std_logic_vector(7 downto 0);
        data1 : out std_logic_vector(7 downto 0);
        command_word : out std_logic_vector(15 downto 0);
        data_ready, ready : out std_logic;
        cs, SCLK, MOSI : out std_logic;
        MISO : in std_logic
    );
end CTRL;

architecture rtl of CTRL is
    type state_t is (boot, config_start, transfer, finish, gap, settle, idle);
    signal state : state_t := boot;
    type config_t is array (0 to 2) of std_logic_vector(15 downto 0);
    -- Block-data update; accel 104 Hz +/-4g; gyro 104 Hz +/-250 dps.
    constant config_words : config_t := (x"1244", x"1040", x"1140");
    signal config_index : natural range 0 to 2 := 0;
    signal configuring : std_logic := '1';
    signal delay_count : natural := 0;
    signal divider : natural range 0 to HALF_PERIOD-1 := 0;
    signal bit_index : natural range 0 to 15 := 15;
    signal tx_word : std_logic_vector(15 downto 0) := (others => '0');
    signal rx_byte : std_logic_vector(7 downto 0) := (others => '0');
    signal sclk_i : std_logic := '1';
    signal miso_meta, miso_sync : std_logic := '0';
    attribute ASYNC_REG : string;
    attribute ASYNC_REG of miso_meta, miso_sync : signal is "TRUE";
begin
    command_word <= tx_word;
    SCLK <= sclk_i;
    ready <= '1' when state = idle else '0';
    process(clk)
    begin
        if rising_edge(clk) then
            miso_meta <= MISO;
            miso_sync <= miso_meta;
            data_ready <= '0';
            if rst = '1' then
                state <= boot;
                delay_count <= 0;
                divider <= 0;
                config_index <= 0;
                configuring <= '1';
                bit_index <= 15;
                tx_word <= (others => '0');
                rx_byte <= (others => '0');
                data1 <= (others => '0');
                cs <= '1';
                sclk_i <= '1';
                MOSI <= '0';
                miso_meta <= '0';
                miso_sync <= '0';
            else
                case state is
                    when boot =>
                        if delay_count = BOOT_CYCLES-1 then
                            delay_count <= 0;
                            state <= config_start;
                        else
                            delay_count <= delay_count + 1;
                        end if;
                    when config_start =>
                        tx_word <= config_words(config_index);
                        configuring <= '1';
                        bit_index <= 15;
                        divider <= 0;
                        cs <= '0';
                        state <= transfer;
                    when idle =>
                        if en = '1' then
                            tx_word <= '1' & addr1(6 downto 0) & x"00";
                            rx_byte <= (others => '0');
                            configuring <= '0';
                            bit_index <= 15;
                            divider <= 0;
                            cs <= '0';
                            state <= transfer;
                        end if;
                    when transfer =>
                        if divider = HALF_PERIOD-1 then
                            divider <= 0;
                            if sclk_i = '1' then
                                -- Mode 3: drive MOSI on the falling edge.
                                sclk_i <= '0';
                                MOSI <= tx_word(bit_index);
                            else
                                -- Sample MISO on the rising edge, after settling.
                                sclk_i <= '1';
                                if bit_index < 8 then
                                    rx_byte <= rx_byte(6 downto 0) & miso_sync;
                                end if;
                                if bit_index = 0 then
                                    state <= finish;
                                else
                                    bit_index <= bit_index - 1;
                                end if;
                            end if;
                        else
                            divider <= divider + 1;
                        end if;
                    when finish =>
                        -- Keep CS low for half a period after the last rising edge.
                        if divider = HALF_PERIOD-1 then
                            divider <= 0;
                            cs <= '1';
                            MOSI <= '0';
                            if configuring = '0' then
                                data1 <= rx_byte;
                                data_ready <= '1';
                            end if;
                            state <= gap;
                        else
                            divider <= divider + 1;
                        end if;
                    when gap =>
                        if divider = HALF_PERIOD-1 then
                            divider <= 0;
                            if configuring = '0' then
                                state <= idle;
                            elsif config_index = 2 then
                                delay_count <= 0;
                                state <= settle;
                            else
                                config_index <= config_index + 1;
                                state <= config_start;
                            end if;
                        else
                            divider <= divider + 1;
                        end if;
                    when settle =>
                        if delay_count = SETTLE_CYCLES-1 then
                            delay_count <= 0;
                            state <= idle;
                        else
                            delay_count <= delay_count + 1;
                        end if;
                end case;
            end if;
        end if;
    end process;
end rtl;
