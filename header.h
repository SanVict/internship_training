#include <stdio.h>
#include <stdlib.h>
#include<stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>

#include <stdatomic.h>
#include <pthread.h>

#include<gst/gst.h>
#include <gst/app/gstappsrc.h>

#define SUCCESS 0
#define FAILURE 1
#define BACK 2

extern int fd;

typedef struct gst_elements
{   
    GstElement *pipeline;
    GstElement *app_src;
    GstElement *decoder;
    GstElement *sink;

}gst_elements;

void *camera_stream(void *arg);

int v4l2_query_capability();
int v4l2_set_format();
int v4l2_buffer_request();
int v4l2_buffer_map();
int v4l2_stream_on();
int v4l2_buffer_dequeue(gst_elements *elements);
int v4l2_buffer_unmap();
int v4l2_streamoff();


int v4l2_class_fetch();
void v4l2_integer_display(struct v4l2_query_ext_ctrl *control);
void v4l2_boolean_display(struct v4l2_query_ext_ctrl *control);
void v4l2_menu_display(struct v4l2_query_ext_ctrl *control);
void v4l2_bitmask_display(struct v4l2_query_ext_ctrl *control);
void v4l2_control_display(struct v4l2_query_ext_ctrl *control);
int v4l2_control_fetch();
int v4l2_control_set();


int gstreamer_pipeline_creation(gst_elements *elements);
int gstreamer_element_creation(gst_elements *elements);
int gstreamer_element_configuration(gst_elements *elements);
int gstreamer_elements_pipeline_link(gst_elements *elements);
int gstreamer_start(gst_elements *elements);
int pipeline_bus(gst_elements *elements);
int pipeline_stop(gst_elements *elements);
int push_frame(gst_elements *elements, const void *data, size_t size);

