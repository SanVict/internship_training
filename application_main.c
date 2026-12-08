#include "header.h"

atomic_int stop_requested = 0;

pthread_t stream_thread;

int is_streaming = 0;
int fd = -1;

void *camera_stream(void *arg) {
  gst_elements elements = {0};
  int camera_started = 0;

  if (gstreamer_pipeline_creation(&elements) == FAILURE) {
    return NULL;
  }
  if (gstreamer_element_creation(&elements) == FAILURE) {
    return NULL;
  }
  if (gstreamer_element_configuration(&elements) == FAILURE) {
    return NULL;
  }
  if (gstreamer_elements_pipeline_link(&elements) == FAILURE) {
    return NULL;
  }
  if (v4l2_query_capability() == FAILURE) {
    return NULL;
  }
  if (v4l2_set_format() == FAILURE) {
    return NULL;
  }
  if (v4l2_buffer_request() == FAILURE) {
    return NULL;
  }
  if (v4l2_buffer_map() == FAILURE) {
    goto cleanup;
  }
  if (gstreamer_start(&elements) == FAILURE) {
    goto cleanup;
  }

  if (v4l2_stream_on() == FAILURE) {
    goto cleanup;
  }
  camera_started = 1;

  while (atomic_load(&stop_requested) == 0) {
    if (atomic_load(&stop_requested) == 1) {
      break;
    }
    if (v4l2_buffer_dequeue(&elements) == FAILURE) {
      printf("Frame capture failed\n");
      break;
    }
    if (pipeline_bus(&elements) == FAILURE) {
      printf("GStreamer pipeline error\n");
      break;
    }
  }

cleanup:

  if (camera_started) {
    v4l2_streamoff();
  } else {
    v4l2_buffer_unmap();
  }
  if (elements.pipeline != NULL) {
    pipeline_stop(&elements);
  }
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    printf("\nargument passing failed\n");
    printf("<./excecutable> <device path>\ntry again....");
    return FAILURE;
  }
  fd = open(argv[1], O_RDWR);
  if (fd < 0) {
    printf("camera opening failed \nprovide proper camera details\n");
    return FAILURE;
  }
  gst_init(&argc, &argv);

  while (1) {
    int choice;
    int ch;
    printf("\n------Camera Stream Manager-----\n");

    if (!is_streaming) {
      printf("1.Stream ON\n");
    } else {
      printf("1.Stream OFF\n");
    }
    printf("2.V4L2 Controls\n");
    printf("3.Resolution and FPS change\n");
    printf("4.Exit\n");
    printf("Enter Your choice :");
    if (scanf("%d", &choice) != 1) {
      printf("Invalid input\n");
      while ((ch = getchar()) != '\n' && ch != EOF)
        ;
      continue;
    }

    switch (choice) {
    case 1: {
      if (!is_streaming) {
        atomic_store(&stop_requested, 0);

        int ret = pthread_create(&stream_thread, NULL, camera_stream, NULL);
        if (ret != 0) {
          printf("Thread creation failed");
          return FAILURE;
        }
        is_streaming = 1;

      } else {
        atomic_store(&stop_requested, 1);
        pthread_join(stream_thread, NULL);
        is_streaming = 0;
      }
      break;
    }
    case 2: {
      int ret;
      while (1) {
        ret = v4l2_class_fetch();
        if (ret == BACK) {
          break;
        }
        if (ret == FAILURE) {
          continue;
        }

        while (1) {
          ret = v4l2_control_fetch();

          if (ret == BACK) {
            break;
          }
          if (ret == FAILURE) {
            continue;
          }
          v4l2_control_set();
        }
      }

      break;
    }
    case 3:
      break;
    case 4:
      close(fd);
      return SUCCESS;

    default:
      printf("Enter valid choice\n");
      break;
    }
  }

  return SUCCESS;
}