#include "asm/clock.h"
#include "asm/gpio.h"


#define		OSC_Hz		24000000
/**
 * @param JL_TIMERx : JL_TIMER0/1/2/3/4/5
 * @param fre : 频率，单位Hz，不小于95
 * @param duty : 初始占空比，0~10000对应0~100%
 * @param port : pwm脚，可选硬件脚，也可选非硬件脚。(建议选择硬件引脚)
 * @param output_ch : 映射通道，当pwm脚选择非硬件脚时有效，这时我们给他分配output_channel 0/1/2
 */
int timer_pwm_init(JL_TIMER_TypeDef *JL_TIMERx, u32 fre, u32 duty, u32 port, int output_ch)
{
    u32 hw_port;
    switch ((u32)JL_TIMERx) {
    case (u32)JL_TIMER0 :
        hw_port = IO_PORTA_05;
        break;
    case (u32)JL_TIMER1 :
        hw_port = IO_PORTC_04;
        break;
    case (u32)JL_TIMER2 :
        hw_port = IO_PORTB_03;
        break;
    case (u32)JL_TIMER3 :
        bit_clr_ie(IRQ_TIME3_IDX);
        hw_port = IO_PORTB_05;
        break;
    case (u32)JL_TIMER4 :
        hw_port = IO_PORTA_01;
        break;
    case (u32)JL_TIMER5 :
        hw_port = IO_PORTB_07;
        break;
    default:
        return (-1);
    }
    if ((output_ch == (-1)) && (hw_port != port)) {
        //not support output_ch
        return (-1);
    }

    //初始化timer
    JL_TIMERx->CON = 0;
    JL_TIMERx->CON |= (0b10 << 2);						//选择晶振时钟源：24MHz
    JL_TIMERx->CON |= (0b0001 << 4);					//时钟源4分频
    JL_TIMERx->PRD = OSC_Hz / (4 * fre);				//设置周期
    JL_TIMERx->PWM = (JL_TIMERx->PRD * duty) / fre;	//0~10000对应0~100g
    JL_TIMERx->CNT = 0;									//清计数值
    if (duty == 0){
        JL_TIMERx->CON &= ~(0b01 << 0);						//计数模式
        gpio_set_output_value(port, 0);
        return 0;
    }
    else{
            JL_TIMERx->CON |= (0b01 << 0);						//计数模式
    }

    if (hw_port == port) {
        gpio_set_die(hw_port, 1);
        gpio_set_pull_up(hw_port, 0);
        gpio_set_pull_down(hw_port, 0);
        gpio_set_direction(hw_port, 0);
        JL_TIMERx->CON |= BIT(8);						//PWM使能
    } else {

        gpio_output_channle(port, output_ch);
        return 1;
    }
    return 0;
}

/**
 * @param JL_TIMERx : JL_TIMER0/1/2/3/4/5
 * @param duty : 占空比，0~10000对应0~100%
 */
void set_timer_pwm_duty(JL_TIMER_TypeDef *JL_TIMERx, u32 duty)
{
    JL_TIMERx->PWM = (JL_TIMERx->PRD * duty) / 10000;	//0~10000对应0~100%
}


void timer_pwm_test(void)
{

    timer_pwm_init(JL_TIMER2, 10000, 5000, IO_PORTC_04, CH2_T2_PWM_OUT);
//    timer_pwm_init(JL_TIMER3, 10000, 5000, IO_PORTB_05, 0);
//    timer_pwm_init(JL_TIMER5, 10000, 8000, IO_PORTB_07, 0);
}

void motor_off(void)
{
    timer_pwm_init(JL_TIMER2, 10000, 0, IO_PORTC_04, CH2_T2_PWM_OUT);
}

void motor_mode_1(void)
{
    timer_pwm_init(JL_TIMER2, 10000, 2000, IO_PORTC_04, CH2_T2_PWM_OUT);
}
void motor_mode_2(void)
{
    timer_pwm_init(JL_TIMER2, 10000, 4000, IO_PORTC_04, CH2_T2_PWM_OUT);
}
void motor_mode_3(void)
{
    timer_pwm_init(JL_TIMER2, 10000, 6000, IO_PORTC_04, CH2_T2_PWM_OUT);
}
void motor_mode_4(void)
{
    timer_pwm_init(JL_TIMER2, 10000, 8000, IO_PORTC_04, CH2_T2_PWM_OUT);
}


u32 motor_mode = 0; //
u32 motor_mode_max = 512;
u32 motor_mode_index = 0;
u8* motor_data_table = NULL;
u32 motor_mode_speed = 20;


u8 motor_mode_data_2[512] =
{
    5	,	10	,	15	,	20	,	25	,	30	,	35	,	40	,	45	,	50	,	55	,	60	,	65	,	70	,	75	,	80	,
    85	,	90	,	95	,	100	,	105	,	110	,	115	,	120	,	125	,	130	,	135	,	140	,	145	,	150	,	155	,	160	,
    165	,	170	,	175	,	180	,	185	,	190	,	195	,	200	,	205	,	210	,	215	,	220	,	225	,	230	,	235	,	240	,
    245	,	250	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,
    255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,
    255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	250	,	245	,
    240	,	235	,	230	,	225	,	220	,	215	,	210	,	205	,	200	,	195	,	190	,	185	,	180	,	175	,	170	,	165	,
    160	,	155	,	150	,	145	,	140	,	135	,	130	,	125	,	120	,	115	,	110	,	105	,	100	,	95	,	90	,	85	,
    85	,	90	,	95	,	100	,	105	,	110	,	115	,	120	,	125	,	130	,	135	,	140	,	145	,	150	,	155	,	160	,
    165	,	170	,	175	,	180	,	185	,	190	,	195	,	200	,	205	,	210	,	215	,	220	,	225	,	230	,	235	,	240	,
    245	,	250	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,
    255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,
    255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	250	,	245	,
    240	,	235	,	230	,	225	,	220	,	215	,	210	,	205	,	200	,	195	,	190	,	185	,	180	,	175	,	170	,	165	,
    160	,	155	,	150	,	145	,	140	,	135	,	130	,	125	,	120	,	115	,	110	,	105	,	100	,	95	,	90	,	85	,
    80	,	75	,	70	,	65	,	60	,	55	,	50	,	45	,	40	,	35	,	30	,	25	,	20	,	15	,	10	,	5	,
    5	,	10	,	15	,	20	,	25	,	30	,	35	,	40	,	45	,	50	,	55	,	60	,	65	,	70	,	75	,	80	,
    85	,	90	,	95	,	100	,	105	,	110	,	115	,	120	,	125	,	130	,	135	,	140	,	145	,	150	,	155	,	160	,
    165	,	170	,	175	,	180	,	185	,	190	,	195	,	200	,	205	,	210	,	215	,	220	,	225	,	230	,	235	,	240	,
    245	,	250	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,
    255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,
    255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	250	,	245	,
    240	,	235	,	230	,	225	,	220	,	215	,	210	,	205	,	200	,	195	,	190	,	185	,	180	,	175	,	170	,	165	,
    160	,	155	,	150	,	145	,	140	,	135	,	130	,	125	,	120	,	115	,	110	,	105	,	100	,	95	,	90	,	85	,
    85	,	90	,	95	,	100	,	105	,	110	,	115	,	120	,	125	,	130	,	135	,	140	,	145	,	150	,	155	,	160	,
    165	,	170	,	175	,	180	,	185	,	190	,	195	,	200	,	205	,	210	,	215	,	220	,	225	,	230	,	235	,	240	,
    245	,	250	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,
    255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,
    255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	255	,	250	,	245	,
    240	,	235	,	230	,	225	,	220	,	215	,	210	,	205	,	200	,	195	,	190	,	185	,	180	,	175	,	170	,	165	,
    160	,	155	,	150	,	145	,	140	,	135	,	130	,	125	,	120	,	115	,	110	,	105	,	100	,	95	,	90	,	85	,
    80	,	75	,	70	,	65	,	60	,	55	,	50	,	45	,	40	,	35	,	30	,	25	,	20	,	15	,	10	,	5
};
u8 motor_mode_data_1[512] =
{
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,
    64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64	,	64
};

u8 motor_mode_data_3[512] =
{
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
    128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,	128	,
};

u8 **motor_mode_list[21] = {
    motor_mode_data_1,
    motor_mode_data_2,
    motor_mode_data_3,
    motor_mode_data_1,
    motor_mode_data_2,
    motor_mode_data_3,
    motor_mode_data_1,
    motor_mode_data_2,
    motor_mode_data_3,
    motor_mode_data_1,
    motor_mode_data_2,
    motor_mode_data_3,
    motor_mode_data_1,
    motor_mode_data_2,
    motor_mode_data_3,
    motor_mode_data_1,
    motor_mode_data_2,
    motor_mode_data_3,
    motor_mode_data_1,
    motor_mode_data_2,
    motor_mode_data_3
};


void motor_mode_reset(void)
{
 //   motor_mode = 0;
    motor_mode_index = 0;
 //   motor_mode_max = 0;
    motor_data_table = NULL;
}

void motor_mode_turn(void)
{
    u32 speed = motor_data_table[motor_mode_index];
    speed *= motor_mode_speed;        // 256转成10000的频率
    timer_pwm_init(JL_TIMER2, 10000, speed, IO_PORTC_04, CH2_T2_PWM_OUT);
}

void motor_speed_down(void)
{
    if (motor_mode_speed <= 35)
        motor_mode_speed++;
}

void motor_speed_up(void)
{
    if (motor_mode_speed > 1)
        motor_mode_speed--;
}

void motor_mode_off(void);
void mote_mode(u8 mode)
{
    if (1 <= mode && mode <= 20)
    {
        motor_mode_off();
        motor_data_table = motor_mode_list[mode];
    }
}

u8 motor_fuck_double_click_flag = 0;
static void motor_cancel_fuck_double_click(void*pirv)
{
    motor_fuck_double_click_flag = 0;
}
void motor_fuck_double_click(void)
{
    motor_fuck_double_click_flag = 1;
    sys_timeout_add(NULL, motor_cancel_fuck_double_click, 200);
}

void motor_mode_change(void)
{
    if (motor_fuck_double_click_flag)
        return;

    motor_fuck_double_click();

    motor_mode_reset();

    motor_mode++;
    if (motor_mode > 20)
        motor_mode = 1;

    motor_data_table = motor_mode_list[motor_mode];

}

void motor_mode_up(void)
{
    if (motor_fuck_double_click_flag)
        return;

    motor_fuck_double_click();

    motor_mode_reset();

    motor_mode++;
    if (motor_mode > 20)
        motor_mode = 1;

    motor_data_table = motor_mode_list[motor_mode];

}

void motor_mode_down(void)
{
    if (motor_fuck_double_click_flag)
        return;

    motor_fuck_double_click();

    motor_mode_reset();

    motor_mode--;
    if (motor_mode < 1)
        motor_mode = 1;

    motor_data_table = motor_mode_list[motor_mode];

}

void motor_on_off(void)
{
    if (motor_fuck_double_click_flag)
        return;

    if (motor_data_table == NULL)
    {
        motor_mode = 0;
        motor_mode_change();
    }
    else
    {
        motor_fuck_double_click();
        motor_mode_reset();
        motor_off();
    }
}

void motor_mode_on(void)
{
    if (motor_fuck_double_click_flag)
        return;

    motor_mode = 0;
    motor_mode_change();
}

void motor_mode_off(void)
{
    if (motor_fuck_double_click_flag)
        return;

    motor_fuck_double_click();
    motor_mode_reset();
    motor_off();

}

;static void motor_mode_contorler(void* priv)
{
    if (motor_data_table == NULL)
    {

        motor_off();
        return;
    }

    motor_mode_index++;

    if (motor_mode_index >= motor_mode_max )
    {
        motor_mode_index = 0;
    }

    motor_mode_turn();
}

void motor_init(void)
{
 	motor_off();

 	sys_timer_add(NULL, motor_mode_contorler, 20);

}

