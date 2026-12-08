#include"header.h"
#include <poll.h>
#include <errno.h>

#define BUFFER_SIZE 4
#define HEIGHT      720
#define WIDTH       1080

struct buffer{
    void *start;
    size_t length;
}v4l2_buffers[BUFFER_SIZE];

int v4l2_query_capability()
{
    struct v4l2_capability capability;
    memset(&capability, 0, sizeof(capability));

    if((ioctl(fd, VIDIOC_QUERYCAP, &capability)) == -1)
    {
        printf("v4l2 query capability failed\n");
        return FAILURE;
    }
    if(!(capability.capabilities & V4L2_CAP_STREAMING))
    {
        printf("device doesn't have capability to stream\n");
        return FAILURE;
    }
     if(!(capability.capabilities & V4L2_CAP_VIDEO_CAPTURE))
    {
        printf("device doesn't have capability to capture\n");
        return FAILURE;
    }
    return SUCCESS;
}

int v4l2_set_format()
{
    struct v4l2_format format;
    memset(&format, 0 , sizeof(format));

    format.type                = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    format.fmt.pix.height      = HEIGHT;
    format.fmt.pix.width       = WIDTH;
    format.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;
    format.fmt.pix.field       = V4L2_FIELD_NONE;

    if((ioctl(fd, VIDIOC_S_FMT, &format)) == -1)
    {
        printf("v4l2 set format failed\n");
        return FAILURE;
    }
    return SUCCESS;
}

int v4l2_buffer_request()
{
    struct v4l2_requestbuffers bufferrequest;

    memset(&bufferrequest, 0, sizeof(bufferrequest));

    bufferrequest.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    bufferrequest.count  = BUFFER_SIZE;
    bufferrequest.memory = V4L2_MEMORY_MMAP;

    if((ioctl(fd, VIDIOC_REQBUFS, &bufferrequest)) == -1)
    {
        printf("buffer request failed\n");
        return FAILURE;
    }
    return SUCCESS;
}

int v4l2_buffer_map()    
{
    struct v4l2_buffer  buffer;
    
    for( int i = 0 ; i < BUFFER_SIZE ; i++)
    {   
        memset(&buffer, 0, sizeof(buffer));
        buffer.index  = i;
        buffer.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buffer.memory = V4L2_MEMORY_MMAP;

        if((ioctl(fd, VIDIOC_QUERYBUF, &buffer)) == -1)   // buffer query 
        {
            printf("v4l2 buffer query failed\n");
            return FAILURE;
        }

        v4l2_buffers[i].length = buffer.length;    //buffer memory map
        v4l2_buffers[i].start  = mmap(NULL , buffer.length, PROT_READ | PROT_WRITE , MAP_SHARED, fd, buffer.m.offset );

        if(v4l2_buffers[i].start == MAP_FAILED)
        {
             v4l2_buffers[i].start = NULL;
             return FAILURE;

        }
        if((ioctl(fd, VIDIOC_QBUF, &buffer)) == -1)  //buffer queue
        {
            printf("Buffer queue failed\n");
            return FAILURE;
        }
    }
    return SUCCESS;
}

int v4l2_stream_on()
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if((ioctl(fd, VIDIOC_STREAMON, &type)) == -1)
    {
        printf("v4l2 stream on failed");
        return FAILURE;
    }
    return SUCCESS;
}

int v4l2_buffer_dequeue(gst_elements *elements)
{
    struct v4l2_buffer dequeuebuffer;
    memset(&dequeuebuffer , 0, sizeof(dequeuebuffer));

    dequeuebuffer.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    dequeuebuffer.memory = V4L2_MEMORY_MMAP;

    if((ioctl(fd, VIDIOC_DQBUF, &dequeuebuffer)) == -1)
    {
        printf("v4l2 buffer dequeue failed");
        return FAILURE;
    }
    int result = push_frame(elements,v4l2_buffers[dequeuebuffer.index].start,dequeuebuffer.bytesused);
    if(result != SUCCESS)
    {
        printf("pushing v4l2 buffers to gstreamer failed");
        return FAILURE;
    }

    if((ioctl(fd, VIDIOC_QBUF, &dequeuebuffer)) == -1)
    {
        printf("v4l2 requeue failed\n");
        return FAILURE;
    }
    return SUCCESS;
}

int v4l2_buffer_unmap()
{
    for (int i = 0; i < BUFFER_SIZE; i++)
    {
        if (v4l2_buffers[i].start != MAP_FAILED && v4l2_buffers[i].start != NULL)
        {
            if (munmap(v4l2_buffers[i].start, v4l2_buffers[i].length) == -1)
            {
                return FAILURE;
            }
            v4l2_buffers[i].start = NULL;
            v4l2_buffers[i].length = 0;
        }
    }
    return SUCCESS;
}

int v4l2_streamoff()
{
    enum v4l2_buf_type type  = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    
    if((ioctl(fd, VIDIOC_STREAMOFF, &type)) == -1)
    {
        printf("v4l2 stream off failed");
        return FAILURE;
    }
    
    if (v4l2_buffer_unmap() == FAILURE)
    {
        return FAILURE;
    }
    
    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = 0;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_REQBUFS, &req) == -1)
    {
        perror("VIDIOC_REQBUFS");
        return FAILURE;
    }
    return SUCCESS;
}

