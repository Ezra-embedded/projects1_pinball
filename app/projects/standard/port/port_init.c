#include "include.h"

sys_cb_t sys_cb AT(.buf.bsp.sys_cb);

void freqdet_init(void);





/* 自定义的代码 */
#if 1 
    
/* 1.按键检测（开关机、清除实时分数、循环播放BGM、显示最高分规则、清空最高分、叶子触发） */
#if 1
// void key_scan(void) {}






#endif /* 按键检测 */


/* 2.数码管刷新 */
#if 1
// void seg7_refresh(void) {}






#endif /* 数码管刷新 */


/* 3.空闲倒数关机 */
#if 1
// void idle_timer_countdown(void) {}





#endif /* 空闲倒数关机 */ 


#endif /* 自定义的代码 */

//timer tick interrupt(5ms)
AT(.com_text.timer)
void usr_tmr5ms_isr(void)
{
/* 自定义的代码 */
#if 1 
    /* 1.按键检测（开关机、清除实时分数、循环播放BGM、显示最高分规则、清空最高分、叶子触发） */
    // key_scan();

    /* 2.数码管刷新 */
    // seg7_refresh();

    /* 3.空闲倒数关机 */
    // idle_timer_countdown();


#endif 




    sys_cb.tmr5ms_cnt++;
#if !USER_KEY_KNOB2_EN && !MATRIX_XY_KEY_SCAN_SEL
    bsp_key_scan();
#endif

#if MUSIC_SDCARD_EN
    sd_detect();
#endif // MUSIC_SDCARD_EN

#if MUSIC_SDCARD1_EN
    sd1_detect();
#endif // MUSIC_SDCARD1_EN

#if RGB_SERIAL_EN
    // spi1_led_data_send_proc();
    sys_cb.rgb_update_flag = 1;
#endif

#if DAC_SOFT_DNR
    if ((sys_cb.tmr5ms_cnt % 2) == 0) {    //10ms检测dac dnr
        dac_dnr_detect();
    }
#endif

    //500ms timer process
    if ((sys_cb.tmr5ms_cnt % 100) == 0) {
        sys_cb.cm_times++;
    }

    //1s timer process
    if ((sys_cb.tmr5ms_cnt % 200) == 0) {
        msg_enqueue(MSG_SYS_1S);
        sys_cb.tmr5ms_cnt = 0;
        sys_cb.lpwr_warning_cnt++;

        #if (DAC_CLASSD_VDET && VBAT_DETECT_EN)
            dac_classd_dec_proc(sys_cb.vbat);
        #endif
    }
}

//timer tick interrupt(1ms)
AT(.com_text.timer)
void usr_tmr1ms_isr(void)
{
    sys_cb.tmr1ms_cnt++;

    if ((sys_cb.tmr1ms_cnt % 5) == 0) {
        usr_tmr5ms_isr();
    }

#if LED_DISP_EN
    if ((sys_cb.tmr1ms_cnt % 50) == 0) {
        led_scan();
    }
#endif // LED_DISP_EN

#if !USER_KEY_KNOB2_EN && MATRIX_XY_KEY_SCAN_SEL
    bsp_key_scan();
#endif

    //100ms timer process
    if ((sys_cb.tmr1ms_cnt % 100) == 0) {
        sys_cb.tmr1ms_cnt = 0;
        if (sys_cb.lpwr_cnt > 0) {
            sys_cb.lpwr_cnt++;
        }
#if MIDI_METRO_EN
        metro_tick_up();
#endif
    }

#if TKEY_SCAN_SWITCH_EN
    if ((sys_cb.tmr1ms_cnt % TKEY_SCAN_TIME) == 0) {
    	tkey_cir_scan_en();
    }
#endif
}

AT(.text.bsp.sys.init)
void power_on_off_init(void)
{
#if SOFT_POWER_ON_OFF
    //避免ADkey睡眠唤醒后状态异常
    // if(POWER_ON_FALL_IO > IO_PA15){
    //     GPIOBFEN &= ~BIT(POWER_ON_FALL_IO-1-IO_PA15);
    //     GPIOBDE  |=  BIT(POWER_ON_FALL_IO-1-IO_PA15);
    //     GPIOBDIR |=  BIT(POWER_ON_FALL_IO-1-IO_PA15);
    // }else{
    //     GPIOAFEN &= ~BIT(POWER_ON_FALL_IO-1);
    //     GPIOADE  |=  BIT(POWER_ON_FALL_IO-1);
    //     GPIOADIR |=  BIT(POWER_ON_FALL_IO-1);
    // }
#endif
}

AT(.rodata.vol)
const u8 maxvol_tbl[4] = {16, 32, 50};

//开user timer前初始化的内容
AT(.text.bsp.sys.init)
static void bsp_var_init(void)
{
    memset(&sys_cb, 0, sizeof(sys_cb));
    sys_cb.ms_ticks = tick_get();
    sys_cb.vol_max = maxvol_tbl[xcfg_cb.vol_max];
    if (SYS_INIT_VOLUME > sys_cb.vol_max) {
        SYS_INIT_VOLUME = sys_cb.vol_max;
    }
    if (WARNING_VOLUME > sys_cb.vol_max) {
        WARNING_VOLUME = sys_cb.vol_max;
    }

    // key_var_init();
    plugin_var_init();

    msg_queue_init();

    dac_cb_init();
#if MUSIC_SDCARD_EN || MUSIC_SDCARD1_EN
    dev_init(is_sd_support());
#endif

#if MUSIC_SDCARD_EN
//    if((xcfg_cb.sddet_iosel == IO_MUX_SDCLK) || (xcfg_cb.sddet_iosel == IO_MUX_SDCMD)) {
//        dev_delay_offline_times(DEV_SDCARD, 3); //复用时, 加快拔出检测. 这里拔出检测为3次.
//    }
#endif

#if MUSIC_SDCARD1_EN
//    if((xcfg_cb.sd1det_iosel == IO_MUX_SDCLK) || (xcfg_cb.sd1det_iosel == IO_MUX_SDCMD)) {
//        dev_delay_offline_times(DEV_SDCARD1, 3); //复用时, 加快拔出检测. 这里拔出检测为3次.
//    }
#endif

#if (MUSIC_UDISK_EN || MUSIC_SDCARD_EN || MUSIC_SDCARD1_EN)
    //fs_var_init();
#endif
}

AT(.text.bsp.sys.init)
static void bsp_io_init(void)
{
    GPIOADE = 0;
    GPIOBDE = 0;
    GPIOGDE = 0x3F;             //MCP FLASH
    uart0_mapping_sel();        //调试UART IO选择或关闭
    mclr_reset_init();

#if MUSIC_SDCARD_EN
    SD_DETECT_INIT();
#endif // MUSIC_SDCARD_EN

#if MUSIC_SDCARD1_EN
    SD1_DETECT_INIT();
#endif // MUSIC_SDCARD1_EN
}

AT(.text.bsp.sys.init)
void bsp_update_init(void)
{
    /// config
    if (!xcfg_init(&xcfg_cb, sizeof(xcfg_cb))) {           //获取配置参数
        printf("xcfg init error\n");
    }

    // io init
    bsp_io_init();

    // var init
    bsp_var_init();
    sys_cb.lang_id = 0;

    // peripheral init
    rtc_init();
    param_init(sys_cb.rtc_first_pwron);

    plugin_init();
    sys_set_tmr_enable(1);

    adpll_init(SYS_CLK_SEL);
#if DAC_EN
    dac_init();
#endif
#if WARNING_UPDATE_DONE
    mp3_res_play(RES_BUF_UPDATE_DONE_MP3, RES_LEN_UPDATE_DONE_MP3, 0);
#endif
}

AT(.text.bsp.sys.init)
void bsp_sys_init(void)
{
    /// config
    if (!xcfg_init(&xcfg_cb, sizeof(xcfg_cb))) {           //获取配置参数
        printf("xcfg init error\n");
    }

    // io init
    bsp_io_init();

    // var init
    bsp_var_init();

    // power init
    pmu_init(0);

    // clock init
    adpll_init(SYS_CLK_SEL);
    set_sys_clk(SYS_CLK_SEL);
    // dbg_clk_out(9, 10);

    // peripheral init
    rtc_init();
    param_init(sys_cb.rtc_first_pwron);
    plugin_init();
    power_on_off_init();        //开关机io初始化

#if IRRX_SW_EN
    irrx_sw_init();
#endif // IRRX_SW_EN

    led_init();
    key_init();

    /// enable user timer for display & dac
    sys_set_tmr_enable(1);

#if LED_DISP_EN
    led_power_up();
#endif // LED_DISP_EN

#if DAC_EN
    dac_init();
#endif

    bsp_change_volume(sys_cb.vol);

#if DAC_DRC_EN
    drc_v3_init((u8 *)RES_BUF_DRC_DAC_MUSIC_DRC, RES_LEN_DRC_DAC_MUSIC_DRC);
#endif

#if EX_SPIFLASH_SUPPORT
    exspiflash_init();
#endif

#if SUPPORT_SDCARD0_MUSIC
    sdcard_music_init();
#endif // SUPPORT_SDCARD0_MUSIC

#if SPI_DUMP_EN
    my_spi_init();
#endif
#if HUART_DEUMP_EN
    huart_dump_init();
#endif

#if HUART_EN
    bsp_huart_init();
#endif

#if USER_UART0_EN
    bsp_uart_init();
#endif

#if MIDI_UART0_EN
    midi_uart_init();
#endif

#if TKEY_MUL_SCAN_EN
    tkey_init();
#endif // TKEY_MUL_SCAN_EN

#if MUSIC_SDCARD_EN
    sd_soft_detect_poweron_check();
#endif // MUSIC_SDCARD_EN

#if SPI1_AUDIO_EN
    spi1_audio_init();
#endif

#if DAC_SOFT_EQ_EN
    dac_set_eq_by_res(&RES_BUF_EQ_DAC_16K_EQ, &RES_LEN_EQ_DAC_16K_EQ);
    // dac_set_eq_by_res(&RES_BUF_EQ_DAC_48K_EQ, &RES_LEN_EQ_DAC_48K_EQ);
#endif

#if WARNING_TONE_EN || MIDI_DEC_BK_EN
    music_res_init();
#endif

#if WARNING_POWER_ON && !SPI1_AUDIO_TEST_EN
    // mp3_res_play(RES_BUF_EN_POWERON_MP3, RES_LEN_EN_POWERON_MP3, 0);
    vmp3_res_play(RES_BUF_EN_POWERON_VMP3, RES_LEN_EN_POWERON_VMP3, 0);
#endif

#if PWM_HW_EN
    pwm_hw_cfg_init();
#endif // PWM_HW_EN

#if PWM_TMR2_EN
    tmr2pwm_cfg_init();
#endif // PWM_TMR2_EN

#if FREQ_DET_EN
    freqdet_init();
#endif // FREQ_DET_EN

#if TMR2_US_EN
    timer2_init();
#endif  //TMR2_US_EN

#if RGB_SERIAL_EN
    spi1_led_init();
    spi1_test_set();
#endif

#if LCD_DISPLAY_EN
    lcd_display_init();
#endif

#if MIDI_EN
    midi_init();
    #if MIDI_REC_EN
        midi_rec_init();
    #endif
    #if MIDI_METRO_EN
        midi_metro_init();
    #endif
#endif

#if UART_S_UPDATE
    uart_upd_init(UART_UPD_PORT_SEL,UART_UPD_BAUD,SYS_CLK_SEL);
    uart_upd_isr_init();
#endif // UART_S_UPDATE
}
