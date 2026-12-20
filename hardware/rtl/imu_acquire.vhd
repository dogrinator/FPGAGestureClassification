library ieee;
use ieee.std_logic_1164.all;
entity imu_acquire is
    generic (HALF_PERIOD:positive:=50; BOOT_CYCLES:positive:=2000000;
             SETTLE_CYCLES:positive:=10000000; TIMEOUT_CYCLES:positive:=20000000);
    port(clk, resetn, MISO : in std_logic;
         CS, SCLK, MOSI : out std_logic;
         bram_dout : in std_logic_vector(31 downto 0);
         bram_addr, bram_din : out std_logic_vector(31 downto 0);
         bram_en : out std_logic; bram_we : out std_logic_vector(3 downto 0));
end;
architecture rtl of imu_acquire is
    signal rst, enable, ready, byte_ready : std_logic;
    signal data_byte, address_byte : std_logic_vector(7 downto 0);
    signal command : std_logic_vector(15 downto 0);
begin
    rst <= not resetn;
    spi : entity work.CTRL generic map(HALF_PERIOD=>HALF_PERIOD,BOOT_CYCLES=>BOOT_CYCLES,SETTLE_CYCLES=>SETTLE_CYCLES)
        port map(clk=>clk,rst=>rst,en=>enable,addr1=>address_byte,data1=>data_byte,
        command_word=>command,data_ready=>byte_ready,ready=>ready,cs=>CS,SCLK=>SCLK,MOSI=>MOSI,MISO=>MISO);
    mailbox : entity work.BRAM_write generic map(TIMEOUT_CYCLES=>TIMEOUT_CYCLES)
        port map(clk=>clk,rst=>rst,data_in=>data_byte,spi_command=>command,
        sensor_addr=>address_byte,data_ready=>byte_ready,spi_ready=>ready,spi_en=>enable,
        bram_dout=>bram_dout,bram_addr=>bram_addr,bram_din=>bram_din,bram_en=>bram_en,bram_we=>bram_we);
end;
