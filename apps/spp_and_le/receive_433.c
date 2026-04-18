#include "receive_433.h"
//#include "../common/device/key/key.h"


#include "debug.h"
//#include "msg.h"
#include "vm.h"

#define LOG_TAG_CONST       NORM
#define LOG_TAG             "[normal]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE

#define printf  log_info

unsigned int Rf_Cnt;
unsigned int Lo_Cnt;
unsigned int Hi_Cnt;

unsigned int Count_Lead;
unsigned int Count_Data_Hi;
unsigned int Count_Data_Lo;

unsigned int Recv_Bit_Cnt;
unsigned int Recv_Byte_Cnt;
unsigned char Recv_Data_Buf;
unsigned char Rf_Data[4];
unsigned int Rf_Control_Data;

unsigned char Rf_Address[4] ={0};

u8 NSong,NVolume;
u8 Timer2 =0;
u8 jk=0;
u8 Mute_flag = 0;
u8 PLAY_FLAG = 0;
u8 P13_LOCK = 0;
u8 Addr_FLAG = 0;    //Press and hold to update the address only once
u8 TIMER2_FLAG = 0;
u8 WDT_TIME =0;
u8 mutenum =0;

extern void delay(volatile u32 t);

void HI_EraseAddress(void)//往flash中写0xff  清除配对
{
    Rf_Address[0] = 0xFF;
    Rf_Address[1] = 0xFF;
    Rf_Address[2] = 0xFF;
    Rf_Address[3] = 0xFF;

//    vm_write(VM_INDEX_433_ADDR, Rf_Address, sizeof(Rf_Address));
}

u32 DATA_433 = 0;


void SEC_USED(.volatile_ram_code) timer0_handle(void)
{
    DATA_433 = gpio_read(IO_PORTB_05);
    switch(Rf_Cnt)
    {
      case 0 :
             //12ms引导码
	          if(!(DATA_433))                                                  //低电平累积次数
		      {
		        Count_Lead++;
		      }
	          else                                                       //高电平判断范围
		      {
				if((Count_Lead >= 150) && (Count_Lead <= 400))           //5.6ms - 16ms
 				   {
					  Count_Lead=0;
                      Recv_Data_Buf = 0x00;                              //初始化参数
					  Count_Data_Hi = 0;
					  Count_Data_Lo = 0;
				      Recv_Bit_Cnt  = 0;
				      Recv_Byte_Cnt = 0;
					  Rf_Cnt=1;
					//  stx_beep_one();
				   }
				else                                                     //范围不对退出
                   {
					  Count_Lead=0;
					  Rf_Cnt=0;
				   }
	          }
      break;

      case 1 :

              //printf("Rf_Cnt = %d\n",Rf_Cnt);                                                      //数据位高电平部分判断
			  if(DATA_433)                                                  //高电平累积次数
			  {
			    //printf("DATA_433 == 1\n");
			    Count_Data_Hi++;
			  }
			  else                                                       //低电平判断范围
			  {
				 if((Count_Data_Hi >= 2) && (Count_Data_Hi <= 90))       // 80us - 2.4ms
					  {
						Hi_Cnt = Count_Data_Hi;                          //存储计数，区分0跟1数据用的
						Count_Data_Hi = 0;
					    Rf_Cnt=2;
					 //   stx_beep_one();
					    //printf("Rf_Cnt ==2 \n");
					  }
				 else
				      {
						Rf_Cnt=0;
					//	stx_beep_one();
						//printf("Rf_Cnt ==0 \n");
					  }
		       	}
      break;

      case 2:
             //printf("Rf_Cnt = %d\n",Rf_Cnt);
                                                                      //数据位低电平部分判断
			 if(DATA_433==0)                                                   //低电平累积次数
			 {
			   Count_Data_Lo++;
			 }
			 else                                                        //高电平判断范围
             {
				 if((Count_Data_Lo >= 2) && (Count_Data_Lo <= 90))       // 80us - 2.4ms
                    {
					    Lo_Cnt = Count_Data_Lo;                          //存储计数，区分0跟1数据用的
                        Count_Data_Lo = 0;
					    Rf_Cnt=3;
					 //   stx_beep_one();
					}
				 else
					 {
						Rf_Cnt=0;

					 }
             }
      break;

  	  case 3 :
  	      //printf("Rf_Cnt = %d\n",Rf_Cnt);
			  Recv_Data_Buf <<= 1;                                      //数据移位
			  if(Hi_Cnt> Lo_Cnt)                                         //0跟1的区分，判断高低电平哪个长
			   {
				 Recv_Data_Buf|=0x01;
			   }
			  else
			   {
				 Recv_Data_Buf&=0xFE;
			   }
			   Recv_Bit_Cnt ++;

			  if(Recv_Bit_Cnt>7)                                        //每8bit整理出一个byte
			   {
			     Rf_Data[Recv_Byte_Cnt]=Recv_Data_Buf;                  //存到数组里面
				 Recv_Bit_Cnt = 0;
				 Recv_Byte_Cnt++;
				 Recv_Data_Buf = 0x00;
				// stx_beep_one();
			   }
			   if (Recv_Byte_Cnt >=3)
               {
                   log_info("=== %02X %02X %02X ===\n", Rf_Data[0], Rf_Data[1], Rf_Data[2]);
                   u8 aaa=0;
                   if (Rf_Data[2] == 0x03)///ON/OFF
                   {
                       stx_beep_one();
                       motor_on_off();
                   }
                   else if (Rf_Data[2] == 0x0C)/// MODE
                   {
                       stx_beep_one();
                        motor_mode_change();
                   }
                   else if (Rf_Data[2] == 0x30)/// VOL-
                   {
                        stx_beep_one();
                        motor_speed_down();
                   }
                   else if (Rf_Data[2] == 0xC0)/// VOL+
                   {
                        stx_beep_set(2);
                        motor_speed_up();
                   }

                  // stx_beep_one();
               }

			   if(Recv_Byte_Cnt>3)                                     //整理出三个byte
			   {

			     Rf_Control_Data=Rf_Data[0]&0xF0;                      //提取4bit控制数据
				 Rf_Cnt = 4;                                           //进入到功能判断
    //             if(LOGE)    printf("Rf_Data[0]%x  Rf_Data[1]%x Rf_Data[2]%x  Rf_Data[3]%x  Rf_Control_Data=0x%x MUTE_LONG=%bd\n\r",Rf_Data[0],Rf_Data[1],Rf_Data[2],Rf_Data[3],Rf_Control_Data,MUTE_LONG);
                 //if(LOGE)    printf("Rf_Data[0]%bd  Rf_Data[1]%bd Rf_Data[2]%bd  Rf_Control_Data  is %bd\n\r",Rf_Data[0],Rf_Data[1],Rf_Data[2],Rf_Control_Data);
			   }
			   else
			   {
				 Rf_Cnt = 1;                                           //不够3byte，继续去解码数据
			   }
      break;

      case 4 :                                                         //功能判断
       //   stx_beep_one();
         //     printf("Rf_Cnt = %d\n",Rf_Cnt);
              switch(Rf_Control_Data)
			  {
				case 0x10 :
                  //  if(LOGE)    printf("[0]:address%x   data:%x | [1]:Address:%x    data:%x    | [2]:Address:%x    data:%x  | [3]:Address:%x    data:%x  \n\r",Rf_Address[0],Rf_Data[0],Rf_Address[1],Rf_Data[1],Rf_Address[2],Rf_Data[2],Rf_Address[3],Rf_Data[3]);

                    //if(MUTE_LONG >2)
                    {
                        if(Addr_FLAG ==0)
                        {
                            P13_LOCK = 1;
                            Rf_Address[0] = Rf_Data[0]&0x0F;
                            Rf_Address[1] = Rf_Data[1];
                            Rf_Address[2] = Rf_Data[2];
                            Rf_Address[3] = Rf_Data[3];
                            Addr_FLAG = 1;
                         //   if(LOGE)    printf("Rf_Address[0]:0x%x  Rf_Address[1]:0x%x Rf_Address[2]:0x%x  Rf_Address[3]:0x%x   Rf_Control_Data  is %d\n\r",Rf_Address[0],Rf_Address[1],Rf_Address[2],Rf_Address[3],Rf_Control_Data);
                            //KEYDOWM_SongChoose(0x1A);
                            //HI_EraseAddress();
                            //HI_SetAddress(Rf_Address[0],Rf_Address[1],Rf_Address[2],Rf_Address[3]);
                            //HI_WDT_WatchDogFeed();//喂狗
                       //     vm_write(VM_INDEX_433_ADDR, Rf_Address, sizeof(Rf_Address));
                         //   post_msg(1, MSG_PLAY_FILE1);
                            delay(1000);
                            P13_LOCK = 0;
                        }
                        break;
                    }

                  //  if(((Rf_Data[0] &0x0F) == Rf_Address[0]) && (Rf_Data[1] == Rf_Address[1]) && (Rf_Data[2]  == Rf_Address[2])&& (Rf_Data[3]  == Rf_Address[3]))
                    {
                      //  if(LOGE)    printf("Receive data AA and play mucis  %bx\n\r",Rf_Control_Data);
                        //if((PLAY_FLAG ==0)&&(mutenum ==0))
                        //{
                            //PLAY_FLAG = 1;
                            //KEYDOWM_SongChoose(NSong);
                            //KEYDOWM_VolumeChoose(NVolume);
                       //     post_msg(1, MSG_PLAY_FILE1);
                       //     post_msg(1, MSG_SET_PLAY_FLAG);//播放四次标志位置1
                         //   stx_beep_set(2);
                            delay(100);
                            //APK_HeadSEND();
                            //APK_CyclePlayMusic();
                            Timer2 =1;
                            //if(TIMER2_FLAG < 1) set_TR2;
                            TIMER2_FLAG++;
                         //   if(LOGE)    printf("11111111111111111\n\r");
                            //while(PLAY_FLAG);
                          //  if(LOGE)    printf("22222222222222222221\n\r");
                        //}
                        break;
                    }


 /*               case 0xA0 :
                    if(P13_LONG >0)
                    {
                        Rf_Address[0] = Rf_Data[0]&0x0F;
                        Rf_Address[1] = Rf_Data[1];
                        Rf_Address[2] = Rf_Data[2];
                        if(LOGE)    printf("Rf_Address[0]:0x%x  Rf_Address[1]:0x%x Rf_Address[2]:0x%x  Rf_Control_Data  is %d\n\r",Rf_Address[0],Rf_Address[1],Rf_Address[2],Rf_Control_Data);
                        KEYDOWM_SongChoose(0x15);
                    }*/
				default:
                    break;
			  }
	  Rf_Cnt = 0;                                                     //做完操作状态回零
      break;

      default:
	  Rf_Cnt = 0;
      break;
     }
}
