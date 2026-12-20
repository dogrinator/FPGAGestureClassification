library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use ieee.std_logic_arith.all;



entity Addr_ctrl is
    Port ( clk  : in STD_LOGIC;
           addr : in std_logic_vector(3 downto 0);
           dout : out std_logic_vector(7 downto 0));
end Addr_ctrl;

architecture Behavioral of Addr_ctrl is
type rom_type is array (0 to 15) of std_logic_vector(7 downto 0);
constant rom : rom_type := (
    x"0F", x"1E", -- WHO_AM_I, STATUS_REG
    x"28", x"29", x"2A", x"2B", x"2C", x"2D", -- accel XYZ
    x"22", x"23", x"24", x"25", x"26", x"27", -- gyro XYZ
    x"0F", x"0F"
);
BEGIN
    process(clk)
    begin
        if(rising_edge(clk))then
        dout<=rom(conv_integer(unsigned(addr)));
    end if;
end process;

end Behavioral;
