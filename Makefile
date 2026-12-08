CC = gcc
CFLAGS = $(shell pkg-config --cflags gstreamer-1.0 gstreamer-app-1.0)
LDLIBS = $(shell pkg-config --libs gstreamer-1.0 gstreamer-app-1.0)

TARGET = stream_manager_out
OBJECT = gstreamer.o v4l2_capture.o v4l2_control.o application_main.o

$(TARGET):$(OBJECT)
	$(CC) -o $(TARGET) $(OBJECT) $(LDLIBS)

gststreamer.o:gstreamer.o
	$(CC) $(CFLAGS) -c gstreamer.c

v4l2_capture.o:v4l2_capture.c
	$(CC) $(CFLAGS) -c v4l2_capture.c

v4l2_control.o:v4l2_control.c
	$(CC) $(CFLAGS) -c v4l2_control.c
	
application_main.o:application_main.c
	$(CC) $(CFLAGS) -c application_main.c
	
clean:
	rm -f $(OBJECT) $(TARGET)