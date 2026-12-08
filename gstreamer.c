#include "header.h"

int gstreamer_pipeline_creation(gst_elements *elements) {
  elements->pipeline = gst_pipeline_new("gstreamer pipeline");

  if (elements->pipeline == NULL) {
    g_printerr("gstreamer pipeline creation failed\n");
    return FAILURE;
  }
  return SUCCESS;
}

int gstreamer_element_creation(gst_elements *elements) {
  elements->app_src = gst_element_factory_make("appsrc", "camera_source");
  elements->decoder = gst_element_factory_make("jpegdec", "decoder");
  elements->sink = gst_element_factory_make("autovideosink", "video_display");

  if (elements->app_src == NULL || elements->decoder == NULL ||
      elements->sink == NULL) {
    g_printerr("Failed to create GStreamer elements\n");
    return FAILURE;
  }
  return SUCCESS;
}

int gstreamer_element_configuration(gst_elements *elements) {
  g_object_set(elements->app_src, "format", GST_FORMAT_TIME, "is-live", TRUE,
               "block", FALSE, "do-timestamp", TRUE, "max-buffers", (guint64)3,
               "leaky-type", GST_APP_LEAKY_TYPE_DOWNSTREAM, NULL);

  return SUCCESS;
}

int gstreamer_elements_pipeline_link(gst_elements *elements) {
  gst_bin_add_many(GST_BIN(elements->pipeline), elements->app_src,
                   elements->decoder, elements->sink, NULL);

  if (!(gst_element_link_many(elements->app_src, elements->decoder,
                              elements->sink, NULL))) {
    g_printerr("gstreamer element linking failed");
    return FAILURE;
  }
  return SUCCESS;
}

int gstreamer_start(gst_elements *elements) {
  GstStateChangeReturn ret;
  ret = gst_element_set_state(elements->pipeline, GST_STATE_PLAYING);
  if (ret == GST_STATE_CHANGE_FAILURE) {
    g_printerr("gstreamer starting failed\n");
    return FAILURE;
  }
  return SUCCESS;
}

int pipeline_bus(gst_elements *elements) {
  GstBus *bus;
  GstMessage *message;
  int result = SUCCESS;

  bus = gst_element_get_bus(elements->pipeline);

  if (bus == NULL)
    return FAILURE;

  message = gst_bus_pop_filtered(bus, GST_MESSAGE_ERROR | GST_MESSAGE_EOS);
  if (message == NULL) {
    gst_object_unref(bus);
    return SUCCESS;
  }

  switch (GST_MESSAGE_TYPE(message)) {
  case GST_MESSAGE_EOS:
    g_print("End of stream\n");
    result = FAILURE;
    break;

  case GST_MESSAGE_ERROR: {
    GError *error = NULL;
    gchar *info = NULL;

    gst_message_parse_error(message, &error, &info);
    if (error != NULL) {
      if (g_strcmp0(error->message, "Output window was closed") == 0) {
        g_print("Video window closed by user\n");
      } else {
        g_printerr("Pipeline error: %s\n", error->message);
      }
    }
    if (info != NULL) {
      g_printerr("Debug information: %s\n", info);
    }
    g_clear_error(&error);
    g_free(info);

    result = FAILURE;
    break;
  }

  default:
    break;
  }
  gst_message_unref(message);
  gst_object_unref(bus);
  return result;
}

int pipeline_stop(gst_elements *elements) {
  GstStateChangeReturn ret;
  ret = gst_element_set_state(elements->pipeline, GST_STATE_NULL);

  if (ret == GST_STATE_CHANGE_FAILURE) {
    g_printerr("pipeline stoping failed\n");
    return FAILURE;
  }
  gst_object_unref(elements->pipeline);

  elements->pipeline = NULL;
  elements->app_src = NULL;
  elements->decoder = NULL;
  elements->sink = NULL;
  return SUCCESS;
}

int push_frame(gst_elements *elements, const void *data, size_t size) {
  GstBuffer *gst_buffer;
  GstFlowReturn ret;

  gst_buffer = gst_buffer_new_allocate(NULL, size, NULL);

  if (gst_buffer == NULL) {
    return FAILURE;
  }
  gst_buffer_fill(gst_buffer, 0, data, size);
  GST_BUFFER_DURATION(gst_buffer) = GST_SECOND / 30;
  ret = gst_app_src_push_buffer(GST_APP_SRC(elements->app_src), gst_buffer);
  if (ret != GST_FLOW_OK) {
    g_printerr("appsrc push failed: %s\n", gst_flow_get_name(ret));
    return FAILURE;
  }

  return SUCCESS;
}