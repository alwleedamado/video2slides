/*
*  Video2Slides video to slide convertor
 *  Copyright (C) 2025  Alwaleed Ahmed
 *  Project Homepage: https://github.com/alwleedamado/video2slides
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, write to the Free Software Foundation, Inc.,
 *  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#include <gst/gst.h>
#include <gst/app/gstappsink.h>
#include <stdio.h>

#ifdef __APPLE__
#include <TargetConditionals.h>
#endif

static GstFlowReturn
on_new_sample(GstAppSink *sink, gpointer user_data) {
    GstSample *sample = gst_app_sink_pull_sample(sink);
    if (sample == NULL) {
        return GST_FLOW_ERROR;
    }
    GstBuffer *buf = gst_sample_get_buffer(sample);
    if (buf == NULL) {
        gst_sample_unref(sample);
        return GST_FLOW_ERROR;
    }
    GstMapInfo map;
    if (gst_buffer_map(buf, &map, GST_MAP_READ)) {
        gpointer data = map.data;
        gsize size = map.size;
        static int frame_count = 0;
        guint8 r = ((guint8*)data)[0];
        guint8 g = ((guint8*)data)[1];
        guint8 b = ((guint8*)data)[2];
        g_print("(%d, %d, %d)", r, g, b);
        gst_buffer_unmap (buf, &map);
    }
    gst_sample_unref (sample);

    return GST_FLOW_OK;
}

gboolean
on_bus_message(GstBus *bus, GstMessage *msg, gpointer user_data) {
    GMainLoop* loop = (GMainLoop *) user_data;

    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
        GError *error;
        gchar *debug;
        gst_message_parse_error(msg, &error, &debug);
        g_printerr("Error %s\n", error->message);
        g_main_loop_quit(loop);
    } else if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_EOS) {
    }

    return TRUE;
}

void printHelp() { printf("video2slides <file-name>"); }

int
video_main(int argc, char *argv[]) {
    if (argc != 3) {
        printHelp();
        return 1;
    }
    gchar *video_file = argv[1];
    gchar *slides_file = argv[2];

    GstElement *sink;
    GstMessage *msg;
    GstStateChangeReturn ret;

    /* Initialize GStreamer */
    gst_init(&argc, &argv);
    gchar *in_pipeline_str = g_strdup_printf(
        "filesrc location=\"%s\" ! decodebin ! videoconvert ! "
        "video/x-raw,format=RGB ! appsink name=sink emit-signals=true",
        video_file);
    GMainLoop *loop = g_main_loop_new(NULL, FALSE);
    GError *error = NULL;
    GstElement *pipeline_in = gst_parse_launch(in_pipeline_str, &error);
    g_free(in_pipeline_str);
    if (error != NULL) {
        g_printerr("Pipeline error: %s\n", error->message);
        g_error_free(error);
        return 1;
    }

    GstElement *appSink = gst_bin_get_by_name(GST_BIN(pipeline_in), "sink");
    if (!appSink) {
        g_printerr("Failed to get appsink element\n");
        gst_object_unref(pipeline_in);
        return 1;
    }
    g_signal_connect(appSink, "new-sample", G_CALLBACK (on_new_sample), NULL);
    gst_object_unref(appSink);

    GstBus *bus = gst_pipeline_get_bus(GST_PIPELINE(pipeline_in));
    gst_bus_add_watch(bus, on_bus_message, loop);
    gst_object_unref(bus);

    gst_element_set_state(pipeline_in, GST_STATE_PLAYING);
    g_main_loop_run(loop);
    gst_element_set_state(pipeline_in, GST_STATE_NULL);
    gst_object_unref(pipeline_in);
    g_main_loop_unref(loop);
    return 0;
}

int
main(int argc, char *argv[]) {
#if defined(__APPLE__) && TARGET_OS_MAC && !TARGET_OS_IPHONE
    return gst_macos_main((GstMainFunc) video_main, argc, argv, NULL);
#else
    return video_main(argc, argv);
#endif
}
