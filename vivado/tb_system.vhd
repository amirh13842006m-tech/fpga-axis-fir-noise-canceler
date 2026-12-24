library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;

entity tb_system is
end tb_system;

architecture Behavioral of tb_system is
    signal clk               : STD_LOGIC := '0';
    signal rst_n             : STD_LOGIC := '0';

    signal ap_ctrl_start     : STD_LOGIC := '0';
    signal ap_ctrl_done      : STD_LOGIC;
    signal ap_ctrl_idle      : STD_LOGIC;
    signal ap_ctrl_ready     : STD_LOGIC;

    -- دقت کن: step ها 12 بیتی هستن و gain ها 16 بیتی!
    signal cfg_step1         : STD_LOGIC_VECTOR(11 downto 0) := (others => '0');
    signal cfg_step2         : STD_LOGIC_VECTOR(11 downto 0) := (others => '0');
    signal cfg_gain1         : STD_LOGIC_VECTOR(15 downto 0) := (others => '0');
    signal cfg_gain2         : STD_LOGIC_VECTOR(15 downto 0) := (others => '0');

    signal M_AXIS_OUT_tdata  : STD_LOGIC_VECTOR(15 downto 0);
    signal M_AXIS_OUT_tready : STD_LOGIC := '1';
    signal M_AXIS_OUT_tvalid : STD_LOGIC;
begin
    -- کلاک 100MHz
    clk <= not clk after 5 ns;

    uut: entity work.design_1_wrapper
        port map (
            clk               => clk,
            rst_n             => rst_n,
            ap_ctrl_start     => ap_ctrl_start,
            ap_ctrl_done      => ap_ctrl_done,
            ap_ctrl_idle      => ap_ctrl_idle,
            ap_ctrl_ready     => ap_ctrl_ready,
            cfg_step1         => cfg_step1,
            cfg_step2         => cfg_step2,
            cfg_gain1         => cfg_gain1,
            cfg_gain2         => cfg_gain2,
            M_AXIS_OUT_tdata  => M_AXIS_OUT_tdata,
            M_AXIS_OUT_tready => M_AXIS_OUT_tready,
            M_AXIS_OUT_tvalid => M_AXIS_OUT_tvalid
        );

    stim_proc: process
    begin
        -- ۱. ریست Active-Low به مدت 200ns (عبور از GSR فیفوها)
        rst_n             <= '0';
        ap_ctrl_start     <= '0';
        M_AXIS_OUT_tready <= '1';
        wait for 200 ns;

        -- ۲. خروج از ریست و کمی مکث برای بیدار شدن FIFO ها
        rst_n <= '1';
        wait for 100 ns;
        wait until rising_edge(clk);

        -- ۳. تنظیم فرکانس‌ها و دامنه‌ها (Q14: 1.0 = 16384)
        cfg_step1 <= std_logic_vector(to_unsigned(64, 12));    -- موج اصلی (64 نمونه/سیکل)
        cfg_gain1 <= std_logic_vector(to_signed(11469, 16));   -- 0.70 (0x2CCD)
        cfg_step2 <= std_logic_vector(to_unsigned(1024, 12));  -- نویز (16 برابر سریع‌تر)
        cfg_gain2 <= std_logic_vector(to_signed(4096, 16));    -- 0.25 (0x1000)

        -- ۴. روشن نگه داشتن پیوسته ژنراتور تا بی‌وقفه موج نویزی تولید و فیلتر بشه
        ap_ctrl_start <= '1';

        wait;
    end process;
end Behavioral;