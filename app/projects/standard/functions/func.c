#include "include.h"

func_cb_t func_cb AT(.buf.func_cb);

void spi1_led_auto_process(void);
void dumphuart_io_test(void);
#if SYS_SLEEP_TIME
static u8 pwroff_flag = 0;
#endif

#if UART_S_UPDATE
bool deal_update_uart_msg(void);
void uart_s_update(void);
#endif // UART_S_UPDATE

AT(.text.func.process)
void print_info(void)
{
    static u32 ticks = 0;
    if (tick_check_expire(ticks,1000)) {
        ticks = tick_get();
        my_printf(".");
        //dumphuart_io_test();
    }
}

AT(.text.func.process)
void func_process(void)
{
    WDT_CLR();
    print_info();

#if RGB_SERIAL_EN
    if (sys_cb.rgb_update_flag) {
        sys_cb.rgb_update_flag = 0;
        SPI1BAUD = get_sysclk_nhz()/SPI_LED_BAUD - 1;//防止修改时钟频率后影响SPILED
        spi1_led_auto_process();
        spi1_led_data_send_proc();
    }
    // spi1_led_auto_process();
    // spi1_led_data_send_proc();
#endif

#if MUSIC_DECODE_BK_EN
    music_decode_process();
#endif
#if VBAT_DETECT_EN
    lowpower_vbat_process();
#if VDDIO_FOLLOW_VBAT_EN
    vddio_follow_vbat_process();
#endif
#endif // VBAT_DETECT_EN

#if HUART_EN
    huart_deal_process();
#endif
#if USER_UART0_EN
    uart_deal_process();
#endif
#if MIDI_UART0_EN
    midi_uart_rx_process();
    midi_uart_tx_process();
#endif
#if MAXTRIX_TRIGLE_KEYBOARD_EN
    maxtrix_triangle_scan_process();
#endif // MAXTRIX_TRIGLE_KEYBOARD_EN
#if TKEY_PRESS_UPDATE
    tkey_press_update();
#endif
#if TKEY_BUF_DOWN_EN
    tkey_tkbuf_down();
#endif
#if (MIDI_EN && MIDI_METRO_EN)
    midi_metro_proc();
#endif
#if PWM_HW_CLK_AUTO_SHIFT
    pwm_clk_sync();
#endif
#if SPI1_AUDIO_EN
    spi1_main_process();
#endif
#if MSC_BREAK_P_SOFT_FADE
    break_play_fade_process();
#endif
    soft_fade_process();
}

//func common message process
AT(.text.func.msg)
void func_message(u16 msg)
{
    switch (msg) {
#if (MIDI_KEYS_TEST || MIDI_REC_TEST_EN)
        case K_VOL_UP:
        #if DAC_SOFT_DNR
            dac_dnr_in();
            set_dac_dnr_sta(1);
        #endif
            mkey_note_onoff(0x96, 0x4A, 0x2D);
            break;
        case KU_VOL_UP:
            mkey_note_onoff(0x96, 0x4A, 0x00);
            break;
        case KLU_VOL_UP:
            mkey_note_onoff(0x96, 0x4A, 0x00);
            break;
#else
        case KU_VOL_UP:
        case KL_VOL_UP:
        case KH_VOL_UP:
#endif
#if MIDI_TEST_EN && MIDI_EN
        #if MIDI_DEC_BK_EN
            #if MIDI_OKON_EN
                midi_song_play(RES_BUF_MID_DEMO_MIDI0_MID, RES_LEN_MID_DEMO_MIDI0_MID, MIDI_MODE_OKON, 0);     //标准midi okon播放示例,先播放再set_midi_okon_next
            #else
            if((get_msc_layer_mode(0) == MSC_MP3) || (get_msc_layer_mode(0) == MSC_MI_NONE)) {
                vmidi_song_play(RES_BUF_MID_DEMO_MIDI1_VMID, RES_LEN_MID_DEMO_MIDI1_VMID, MIDI_MODE_NORM, 0);  //vmidi大循环播放示例
            }
            else{
                mp3_song_play(RES_BUF_EN_NUM127_MP3, RES_LEN_EN_NUM127_MP3, 0);
            }
            #endif
        #else
            vmidi_res_play(RES_BUF_MID_DEMO_MIDI1_VMID, RES_LEN_MID_DEMO_MIDI1_VMID);       //vmidi独占播放示例
        #endif
#else
            bsp_set_volume(bsp_volume_inc(sys_cb.vol, 1));
#endif
            break;

        case KU_VOL_DOWN:
        case KL_VOL_DOWN:
        case KH_VOL_DOWN:
#if MIDI_REC_TEST_EN
            if(get_midi_rec_state() == REC_STATE_NULL) {
                midi_rec_start();
            }
            else{
                midi_rec_stop();
            }
#endif
#if MIDI_TEST_EN && MIDI_EN
        #if MIDI_DEC_BK_EN
            midi_song_play(RES_BUF_MID_DEMO_MIDI0_MID, RES_LEN_MID_DEMO_MIDI0_MID, MIDI_MODE_NORM, 0);         //标准midi播放示例
            #else
            vmidi_res_play(RES_BUF_MID_DEMO_MIDI2_VMID, RES_LEN_MID_DEMO_MIDI2_VMID);
        #endif
#else
            bsp_set_volume(bsp_volume_dec(sys_cb.vol, 1));
#endif
            break;

        case KU_MODE:
        case KU_MODE_POWER:
        case KL_PLAY_MODE:
            func_cb.sta = FUNC_NULL;
            break;

        case KD_VOL_DOWN:
            break;

        case KU_PLAY:
        case KL_PLAY:
        case KH_PLAY:
        case KD_PLAY:
#if MSC_BREAK_P_SOFT_FADE
            mp3_song_play(RES_BUF_EN_POWERON_MP3, RES_LEN_EN_POWERON_MP3, 0);
#endif
#if MIDI_TEST_EN && (!MIDI_OKON_EN) && MIDI_EN
            midi_control(MIDI_STOP);
#endif
#if MIDI_OKON_EN && MIDI_EN
            set_midi_okon_next(1);
            // u8 next_note, next_vel, next_ch;
            // if(get_next_note_info(&next_note, &next_vel, &next_ch)) {
            //     my_printf("next note: %d, vel: %d, ch: %d\n", next_note, next_vel, next_ch);
            // } else {
            //     my_printf("no next note\n");
            // }

            if(get_next_note() != 0xFF) {
                my_printf("next note: %d\n", get_next_note());
            } else {
                my_printf("no next note\n");
            }
#endif
            break;

#if MSC_BREAK_P_SOFT_FADE
        case KU_AB_PLAY:
            wav_song_play(MSC_LAYER1, RES_BUF_EN_DNOTE_WAV, RES_LEN_EN_DNOTE_WAV, 0);
        break;
#endif

#if MUSIC_SDCARD_EN
        case EVT_SD_INSERT:
            if (dev_is_online(DEV_SDCARD)) {
                sys_cb.cur_dev = DEV_SDCARD;
                func_cb.sta = FUNC_MUSIC;
            }
            break;
#endif // MUSIC_SDCARD_EN

#if MUSIC_SDCARD1_EN
        case EVT_SD1_INSERT:
            if (dev_is_online(DEV_SDCARD1)) {
                sys_cb.cur_dev = DEV_SDCARD1;
                func_cb.sta = FUNC_MUSIC;
            }
            break;
#endif // MUSIC_SDCARD1_EN

#if MIX_PWR_DOWN_EN
        case KLH_PLAY_POWER:
            mix_pwr_down(1);
            break;
        case KLH_MODE_POWER:
            mix_pwr_down(0);
            break;
#else
        case KU_PLAY_POWER:
            // lsbc_song_play(RES_BUF_EN_SHIN_LSBC, RES_LEN_EN_SHIN_LSBC, 0);
#if MSC_MP3_LINK_EN
            mp3_song_link_init(MSC_MP3_VMP3_LINK1_NUM);
#endif
            break;
        //长按PP/POWER软关机(通过PWROFF_PRESS_TIME控制长按时间)
        case KLH_PLAY_POWER:
        case KLH_MODE_POWER:
        case KLH_HSF_POWER:
        case KLH_POWER:
            sys_cb.pwrdwn_tone_en = 1;
            func_cb.sta = FUNC_PWROFF;
            break;
#endif
        case K_NEXT:
            #if MIDI_REC_TEST_EN
            midi_rec_stop();
            midi_rec_play();
            #endif
            break;
        case K_PREV:
            #if MIDI_REC_TEST_EN
            midi_rec_play_switch();
            #endif
            break;

        case MSG_SYS_1S:
#if SYS_SLEEP_TIME      //自动休眠
            pwroff_flag++;
            if(pwroff_flag == SYS_SLEEP_TIME){
                pwroff_flag = 0;
                sys_cb.pwrdwn_tone_en = 1;
                func_cb.sta = FUNC_PWROFF;
            }
#endif
            break;

#if IRRX_SW_EN || TKEY_SLEEP_MODE
        case KU_IR_POWER:
            func_cb.sta = FUNC_SLEEPMODE;
            break;
#endif

#if UART_S_UPDATE
        case EVT_UART_UPDATE:
            if(deal_update_uart_msg()) {
                func_cb.sta = FUNC_NULL;
            }
            break;
#endif

#if MUL_PWRON_IO_EN
        case KEY_NUM_0:
            dac_fade_in(6);
            dac_fade_out(6);
            break;
        case KEY_NUM_1:
            dac_fade_in(6);
            dac_fade_out(6);
            break;
        case KEY_NUM_2:
        case KEY_NUM_3:
        case KEY_NUM_4:
        case KEY_NUM_5:
        case KEY_NUM_6:
        case KEY_NUM_7:
        case KEY_NUM_8:
        case KEY_NUM_9:
        case KEY_NUM_P100:
            break;
#endif
        default:
            break;

    }

    //调节音量，3秒后写入flash
    if ((sys_cb.cm_vol_change) && (sys_cb.cm_times >= 6)) {
        sys_cb.cm_vol_change = 0;
        cm_sync();
    }
}

///进入一个功能的总入口
AT(.text.func)
void func_enter(void)
{
#if (GUI_SELECT != GUI_NO)
    gui_box_clear();
#endif
    param_sync();
    func_cb.mp3_res_play = NULL;
    func_cb.set_vol_callback = NULL;
//    bsp_clr_mute_sta();
}

AT(.text.func)
void func_exit(void)
{
#if UART_S_UPDATE
    uart_s_update();
#endif // UART_S_UPDATE
    u8 func_num;
    u8 funcs_total = get_funcs_total();

    for (func_num = 0; func_num != funcs_total; func_num++) {
        if (func_cb.last == func_sort_table[func_num]) {
            break;
        }
    }
    func_num++;                                     //切换到下一个任务
    if (func_num >= funcs_total) {
        func_num = 0;
    }
    func_cb.sta = func_sort_table[func_num];        //新的任务
}

AT(.text.func)
void func_run(void)
{
    printf("%s\n", __func__);
    while (1) {
        func_enter();
        switch (func_cb.sta) {
#if FUNC_MUSIC_EN
        case FUNC_MUSIC:
            func_music();
            break;
#endif // FUNC_MUSIC_EN

#if EX_SPIFLASH_SUPPORT
        case FUNC_EXSPIFLASH_MUSIC:
            func_exspiflash_music();
            break;
#endif // EX_SPIFLASH_SUPPORT

#if FUNC_CLOCK_EN
        case FUNC_CLOCK:
            func_clock();
            break;
#endif // FUNC_CLOCK_EN

#if FUNC_IDLE_EN
        case FUNC_IDLE:
            func_idle();
            break;
#endif // FUNC_IDLE_EN

        case FUNC_PWROFF:
            func_pwroff(sys_cb.pwrdwn_tone_en);
            break;

        case FUNC_SLEEPMODE:
            func_sleepmode();
            break;

        default:
            func_exit();
            break;
        }
    }
}




















void auto_shutdown_process(void) {
    static u8 pwroff_flag = 0;

    /* 检测是否空闲 */
    // if(!idle) {
    //     // pwroff_flag = 0;
    // }

    u16 msg = msg_dequeue();
    if (msg == MSG_SYS_1S) {
        pwroff_flag++;
        if (pwroff_flag == 5) {
        // if (pwroff_flag == 180) {
            pwroff_flag = 0;
            sfunc_pwroff();
        }
    } 
    else {
        msg_enqueue(msg);
    }
}








void user_main(void) {

    /* 初始化 */
    /* 1.IO 初始化 */
    
    /* 2.数组初始化 */

    /* 3.设备初始化：灯闪、关机、BGM_play_flag = 1 */

    while (1) {
        func_process(); // 系统自带的process

        /* 1.开关机 按键处理函数 */

        /* 2.清除分数 按键处理函数 */

        /* 3.BGM循环 按键处理函数 */

        /* 4.显示最高分规则 按键处理函数 */

        /* 5.清除最高分规则 按键处理函数 */
        
        /* 6.叶子 按键处理函数 */

        /* 7.每达到100分 播放欢呼音频 处理函数 */
        // 检测 实时分数 全局变量
        
        /* 8.自动关机处理函数 */
        // auto_shutdown_process();

    }   
}

