#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "lv_drivers/display/fbdev.h"
#include "lv_drivers/indev/evdev.h"
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "./inc/dir.h"    
#include "./inc/lcd.h"
#include "./inc/yuyv.h"

#define DISP_BUF_SIZE (128 * 1024)
pthread_t pid; // 线程事情的id，为了后面创建线程使用
//设置摄像头启动变量
int video_show_flag = 0;
//设置抓拍变量
int take_photo_flag = 0;
char recognize[20]="./a.out photo.jpg";

void *real_time_video()
{
	//定义存储摄像头数据的jpg缓冲区
	struct jpg_data video_buf;
	
	//1.初始化摄像头设备
	linux_v4l2_yuyv_init("/dev/video7");
	
	//2.启动摄像头
	linux_v4l2_start_yuyv_capturing();
	
	//循环采集数据与输出
	while(1)
	{
		//3.获取摄像头数据（存放jpg文件流：存放到video_buf）
		linux_v4l2_get_yuyv_data(&video_buf);
		
		//4.把摄像头数据显示到LCD上
		lcd_draw_camera(0, 0, 700, 480, video_buf.jpg_data, video_buf.jpg_size);
		
		if(take_photo_flag == 1)	//进行抓拍
		{
			//创建一个新的文件
            //spritf();
			int fd = open("photo.jpg",O_RDWR|O_CREAT,0777);
			if(fd == -1)
			{
				perror("拍照失败");
				continue;
			}
			//将图片数据写入文件中
			write(fd,video_buf.jpg_data,video_buf.jpg_size);
			//关闭文件保存
			close(fd);
			//清空抓拍的标志位
			take_photo_flag = 0;
		}
		if(video_show_flag == 0)
			break;
	}
	
	//4.停止摄像头
	linux_v4l2_yuyv_quit();

	return NULL;
}

static void btn_event_cb1(lv_event_t * e)
{
    printf("start\n");
    printf("打开摄像头\n");
    pthread_create(&pid, NULL, real_time_video, NULL);
    video_show_flag = 1;
}
static void btn_event_cb2(lv_event_t * e)
{
    printf("close\n");
    printf("关闭摄像头\n");
    video_show_flag = 0;
}
static void btn_event_cb3(lv_event_t * e)
{
    printf("start\n");
    take_photo_flag = 1;	//抓拍
	printf("抓拍\n");
    system(recognize);
}
int main(void)
{
    /*LittlevGL init*/
    lv_init();

    /*Linux frame buffer device init*/
    fbdev_init();

    /*A small buffer for LittlevGL to draw the screen's content*/
    static lv_color_t buf[DISP_BUF_SIZE];

    /*Initialize a descriptor for the buffer*/
    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf, NULL, DISP_BUF_SIZE);

    /*Initialize and register a display driver*/
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf   = &disp_buf;
    disp_drv.flush_cb   = fbdev_flush;
    disp_drv.hor_res    = 800;
    disp_drv.ver_res    = 480;
    lv_disp_drv_register(&disp_drv);

    evdev_init();
    static lv_indev_drv_t indev_drv_1;
    lv_indev_drv_init(&indev_drv_1); /*Basic initialization*/
    indev_drv_1.type = LV_INDEV_TYPE_POINTER;

    /*This function will be called periodically (by the library) to get the mouse position and state*/
    indev_drv_1.read_cb = evdev_read;
    lv_indev_t *mouse_indev = lv_indev_drv_register(&indev_drv_1);


    /*Set a cursor for the mouse*/
    LV_IMG_DECLARE(mouse_cursor_icon)
    lv_obj_t * cursor_obj = lv_img_create(lv_scr_act()); /*Create an image object for the cursor */
    lv_img_set_src(cursor_obj, &mouse_cursor_icon);           /*Set the image source*/
    lv_indev_set_cursor(mouse_indev, cursor_obj);             /*Connect the image  object to the driver*/

    lcd_open();
    lcd_clear();
    /*Create a Demo*/
   lv_obj_t *main_draw = lv_obj_create(NULL);

   lv_obj_t *btn1 = lv_btn_create(main_draw);
   lv_obj_set_size(btn1, 100, 50);
   lv_obj_set_pos(btn1, 700, 150);
   lv_obj_t *label1 = lv_label_create(btn1);
   lv_label_set_text(label1, "open");
   lv_obj_align(label1, LV_ALIGN_CENTER, 0, 0);
   lv_obj_add_event_cb(btn1, btn_event_cb1, LV_EVENT_CLICKED, NULL);
   
   lv_obj_t *btn2 = lv_btn_create(main_draw);
   lv_obj_set_size(btn2, 100, 50);
   lv_obj_set_pos(btn2, 700, 250);
   lv_obj_t *label2 = lv_label_create(btn2);
   lv_label_set_text(label2, "close");
   lv_obj_align(label2, LV_ALIGN_CENTER, 0, 0);
   lv_obj_add_event_cb(btn2, btn_event_cb2, LV_EVENT_CLICKED, NULL);

   lv_obj_t *btn3 = lv_btn_create(main_draw);
   lv_obj_set_size(btn3, 100, 50);
   lv_obj_set_pos(btn3, 700, 350);
   lv_obj_t *label3 = lv_label_create(btn3);
   lv_label_set_text(label3, "take photo");
   lv_obj_align(label3, LV_ALIGN_CENTER, 0, 0);
   lv_obj_add_event_cb(btn3, btn_event_cb3, LV_EVENT_CLICKED, NULL);

   //加载画布
   lv_scr_load(main_draw);

    /*Handle LitlevGL tasks (tickless mode)*/
    while(1) {
        lv_timer_handler();
        usleep(5000);
    }

    return 0;
}

/*Set in lv_conf.h as `LV_TICK_CUSTOM_SYS_TIME_EXPR`*/
uint32_t custom_tick_get(void)
{
    static uint64_t start_ms = 0;
    if(start_ms == 0) {
        struct timeval tv_start;
        gettimeofday(&tv_start, NULL);
        start_ms = (tv_start.tv_sec * 1000000 + tv_start.tv_usec) / 1000;
    }

    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t now_ms;
    now_ms = (tv_now.tv_sec * 1000000 + tv_now.tv_usec) / 1000;

    uint32_t time_ms = now_ms - start_ms;
    return time_ms;
}