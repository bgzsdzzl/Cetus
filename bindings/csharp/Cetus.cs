using System.Runtime.InteropServices;
using System.Text;

namespace Cetus;

public enum Backend : uint { Auto = 0, Vulkan = 1, D3D12 = 2, Metal = 3, OpenGL = 4 }
public enum ShaderFormat : uint { Spv = 0, Dxil = 1 }
public enum PostProcessEffect : uint { Grayscale = 0, Invert = 1, Sepia = 2, Tonemap = 3 }
public static class OpenGLVersion
{
    public const uint Auto = 0;
    public const uint V33 = 33;
    public const uint V46 = 46;
}

[System.Flags]
public enum WindowFlags : uint { Default = 0, Frameless = 1, Fullscreen = 2 }

public enum Signal : uint
{
    Destroyed = 0, Clicked = 1, ValueChanged = 2, TextChanged = 3,
    Toggled = 4, CurrentIndexChanged = 5, Resized = 6, Closed = 7, Timeout = 8
}

public enum CtEasing : uint
{
    Linear = 0, EaseInQuad = 1, EaseOutQuad = 2, EaseInOutQuad = 3,
    EaseInCubic = 4, EaseOutCubic = 5, EaseInOutCubic = 6,
    EaseInSine = 7, EaseOutSine = 8, EaseInOutSine = 9,
    EaseInExpo = 10, EaseOutExpo = 11, EaseOutBack = 12,
    EaseOutElastic = 13, EaseOutBounce = 14, Spring = 15
}

[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
public delegate void CtAnimationCallback(IntPtr anim, float value, IntPtr user);

[StructLayout(LayoutKind.Sequential)]
public struct WindowDesc
{
    public uint Width;
    public uint Height;
    public IntPtr Title;
}

[StructLayout(LayoutKind.Sequential)]
public struct Vertex
{
    public float X, Y, R, G, B, A, U, V;
}

[StructLayout(LayoutKind.Sequential)]
public struct Vertex3D
{
    public float X, Y, Z, R, G, B, A, U, V;
}

public sealed class CetusException : Exception
{
    public CetusException(string message) : base(message) { }
}

public static class Native
{
    private const string Lib = "libcetus";

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_initialize();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_shutdown();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_version();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_version_string();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)] public static extern IntPtr ct_last_error();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_backend_available(Backend backend);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_instance_create(Backend backend, out IntPtr instance);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_instance_create_with_opengl_version(Backend backend, uint version, out IntPtr instance);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_opengl_version(IntPtr instance);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_device_opengl_version(IntPtr device);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_instance_destroy(IntPtr instance);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern Backend ct_instance_backend(IntPtr instance);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)] public static extern IntPtr ct_instance_backend_name(IntPtr instance);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_window_create(ref WindowDesc desc, out IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_window_create_with_flags(ref WindowDesc desc, uint flags, out IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_window_destroy(IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_window_set_frameless(IntPtr window, int frameless);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_window_frameless(IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_window_set_fullscreen(IntPtr window, int fullscreen);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_window_fullscreen(IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_window_poll_events(IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_window_should_close(IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_window_width(IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_window_height(IntPtr window);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_device_create(IntPtr instance, out IntPtr device);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_device_destroy(IntPtr device);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_device_wait_idle(IntPtr device);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_buffer_create(IntPtr device, nuint size, IntPtr data, out IntPtr buffer);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_buffer_destroy(IntPtr buffer);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_buffer_update(IntPtr buffer, nuint offset, IntPtr data, nuint size);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern nuint ct_buffer_size(IntPtr buffer);

    public delegate void Slot(IntPtr sender, uint signal, IntPtr user);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_object_create(IntPtr parent, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_object_destroy(IntPtr obj);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_object_set_parent(IntPtr obj, IntPtr parent);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_object_parent(IntPtr obj);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_object_child_count(IntPtr obj);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_object_child_at(IntPtr obj, uint index);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_object_name(IntPtr obj);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_object_connect(IntPtr sender, uint signal, IntPtr receiver, Slot slot, IntPtr user);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_object_disconnect(IntPtr sender, uint signal, int connection);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_object_emit(IntPtr sender, uint signal);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_object_set_property(IntPtr obj, [MarshalAs(UnmanagedType.LPUTF8Str)] string key, [MarshalAs(UnmanagedType.LPUTF8Str)] string value);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_object_property(IntPtr obj, [MarshalAs(UnmanagedType.LPUTF8Str)] string key);

    public delegate void FrameCallback(IntPtr user);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_app_create(int argc, IntPtr argv, [MarshalAs(UnmanagedType.LPUTF8Str)] string name);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_app_destroy(IntPtr app);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_app_instance();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern string ct_app_name(IntPtr app);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_app_exec(IntPtr app);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_app_quit(IntPtr app);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_app_process_events(IntPtr app);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_app_add_window(IntPtr app, IntPtr window);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_app_set_frame_callback(IntPtr app, FrameCallback cb, IntPtr user);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_timer_create(IntPtr app, uint intervalMs);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_timer_destroy(IntPtr timer);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_timer_start(IntPtr timer);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_timer_stop(IntPtr timer);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_app_set_clipboard(IntPtr app, [MarshalAs(UnmanagedType.LPUTF8Str)] string text);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_app_clipboard(IntPtr app);

    [StructLayout(LayoutKind.Sequential)] public struct ModelIndex { public int Row, Column; public IntPtr Internal; }
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_model_create(IntPtr parent);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_model_destroy(IntPtr model);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_model_row_count(IntPtr model);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_model_column_count(IntPtr model);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_model_data(IntPtr model, ModelIndex index, uint role);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_model_set_data(IntPtr model, ModelIndex index, uint role, [MarshalAs(UnmanagedType.LPUTF8Str)] string value);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_model_insert_rows(IntPtr model, int row, int count);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_model_remove_rows(IntPtr model, int row, int count);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern ModelIndex ct_model_index(int row, int column);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern ModelIndex ct_model_index_parent(int row, int column, ModelIndex parent);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern ModelIndex ct_model_parent(ModelIndex index);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_model_row_count_parent(IntPtr model, ModelIndex parent);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_model_has_children(IntPtr model, ModelIndex index);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_model_set_expanded(IntPtr model, ModelIndex index, int expanded);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_model_is_expanded(IntPtr model, ModelIndex index);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern ModelIndex ct_model_append_child(IntPtr model, ModelIndex parent, IntPtr[] values, int count);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_model_set_column_count(IntPtr model, int columns);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_model_set_header_data(IntPtr model, int column, [MarshalAs(UnmanagedType.LPUTF8Str)] string text);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_model_header_data(IntPtr model, int column);
    public delegate void DelegateDisplay(IntPtr model, ModelIndex index, IntPtr buffer, nuint size, IntPtr r, IntPtr g, IntPtr b, IntPtr user);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_delegate_create(IntPtr parent, DelegateDisplay display, IntPtr user);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_delegate_destroy(IntPtr del);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_table_view_set_delegate(IntPtr view, IntPtr del);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_table_view_current_column(IntPtr view);

    [StructLayout(LayoutKind.Sequential)] public struct MetaProperty
    {
        public IntPtr Name; public uint Kind; public int Readable; public int Writable;
    }
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_meta_find([MarshalAs(UnmanagedType.LPUTF8Str)] string className);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_meta_class_name(IntPtr meta);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_meta_property_count(IntPtr meta);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern MetaProperty ct_meta_property_at(IntPtr meta, int index);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_meta_signal_count(IntPtr meta);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_meta_signal_at(IntPtr meta, int index);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_object_set_class(IntPtr obj, [MarshalAs(UnmanagedType.LPUTF8Str)] string className);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_object_meta(IntPtr obj);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_object_class_name(IntPtr obj);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_meta_invoke(IntPtr obj, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, [MarshalAs(UnmanagedType.LPUTF8Str)] string? value);

    public enum StyleTheme : uint { Dark = 0, Light = 1 }
    public enum ColorRole : uint
    {
        Window = 0, WindowText = 1, Base = 2, Text = 3, Button = 4,
        ButtonText = 5, Highlight = 6, HighlightText = 7, Border = 8, Disabled = 9
    }
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_style_create(uint theme);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_style_destroy(IntPtr style);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_style_set_color(IntPtr style, uint role, float r, float g, float b, float a);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_style_color(IntPtr style, uint role, out float r, out float g, out float b, out float a);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_style_set_metrics(IntPtr style, float padding, float spacing, float radius);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_style_metrics(IntPtr style, out float padding, out float spacing, out float radius);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_style_set_font_size(IntPtr style, float size);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern float ct_style_font_size(IntPtr style);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_app_set_style(IntPtr app, IntPtr style);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_app_style(IntPtr app);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_swapchain_create(IntPtr device, IntPtr window, out IntPtr swapchain);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_swapchain_destroy(IntPtr swapchain);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_shader_create(IntPtr device, IntPtr vs, nuint vsLen, IntPtr fs, nuint fsLen, ShaderFormat format, out IntPtr shader);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_shader_destroy(IntPtr shader);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_pipeline_create(IntPtr device, IntPtr swapchain, IntPtr shader, out IntPtr pipeline);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_pipeline_destroy(IntPtr pipeline);

    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_begin_frame(IntPtr swapchain);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_begin_render_pass(IntPtr swapchain, float r, float g, float b, float a);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_bind_pipeline(IntPtr swapchain, IntPtr pipeline);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_draw(IntPtr swapchain, uint vertices, uint instances);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_draw_vertices(IntPtr swapchain, IntPtr pipeline, IntPtr vertices, uint count);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_post_process(IntPtr swapchain, IntPtr pipeline, IntPtr source);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_post_process_builtin(IntPtr device, IntPtr swapchain, IntPtr source, PostProcessEffect effect);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_pipeline_create_for_target(IntPtr device, IntPtr target, IntPtr shader, int use3D, int depthTest, out IntPtr pipeline);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_render_target_create(IntPtr device, IntPtr swapchain, uint width, uint height, out IntPtr target);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_render_target_create_with_depth(IntPtr device, IntPtr swapchain, uint width, uint height, int depth, out IntPtr target);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_render_target_destroy(IntPtr target);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_render_target_get_size(IntPtr target, out uint width, out uint height);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_render_target_read_pixels(IntPtr target, IntPtr pixels);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_render_target_texture(IntPtr target);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_render_target_begin(IntPtr target, float r, float g, float b, float a);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_render_target_bind_pipeline(IntPtr target, IntPtr pipeline);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_render_target_bind_texture(IntPtr target, IntPtr texture);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_render_target_draw(IntPtr target, uint vertices, uint instances);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_render_target_draw_vertices(IntPtr target, IntPtr pipeline, IntPtr vertices, uint count);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_render_target_draw_vertices3d(IntPtr target, IntPtr pipeline, IntPtr vertices, uint count);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_camera_create();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_camera_destroy(IntPtr camera);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_camera_set_perspective(IntPtr camera, float fovY, float aspect, float nearZ, float farZ);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_camera_look_at(IntPtr camera, float eyeX, float eyeY, float eyeZ, float targetX, float targetY, float targetZ, float upX, float upY, float upZ);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_mesh_create();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_mesh_destroy(IntPtr mesh);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_mesh_set_vertices(IntPtr mesh, IntPtr vertices, uint count);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_mesh_set_indices(IntPtr mesh, IntPtr indices, uint count);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_mesh_vertex_count(IntPtr mesh);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_mesh_index_count(IntPtr mesh);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_mesh_draw(IntPtr mesh, IntPtr swapchain, IntPtr pipeline, IntPtr camera);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_mesh_draw_indexed(IntPtr mesh, IntPtr target, IntPtr pipeline, IntPtr camera);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_render_target_end(IntPtr target);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_end_post_process(IntPtr swapchain);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_end_render_pass(IntPtr swapchain);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_end_frame(IntPtr swapchain, int vsync);

    public static string LastError()
    {
        IntPtr p = ct_last_error();
        return p == IntPtr.Zero ? "unknown error" : Marshal.PtrToStringAnsi(p) ?? "unknown error";
    }

    public static void Check(uint result)
    {
        if (result != 0) throw new CetusException(LastError());
    }

    /* ---- animation ---- */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern float ct_easing_eval(CtEasing easing, float t);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_animation_create(float from, float to, uint durationMs, CtEasing easing, CtAnimationCallback? callback, IntPtr user);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_destroy(IntPtr anim);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_set_callback(IntPtr anim, CtAnimationCallback? callback, IntPtr user);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_set_range(IntPtr anim, float from, float to);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_set_duration(IntPtr anim, uint durationMs);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_set_easing(IntPtr anim, CtEasing easing);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_set_loop(IntPtr anim, int loop);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_set_pingpong(IntPtr anim, int pingpong);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_start(IntPtr anim);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_stop(IntPtr anim);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_reset(IntPtr anim);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_animation_is_running(IntPtr anim);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern int ct_animation_tick(IntPtr anim, uint dtMs);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern float ct_animation_value(IntPtr anim);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern float ct_animation_progress(IntPtr anim);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_animation_elapsed(IntPtr anim);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern void ct_animation_update_all(uint dtMs);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern uint ct_animation_count();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_animation_slider(IntPtr widget, float to, uint durationMs, CtEasing easing);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_animation_progress_bar(IntPtr widget, float to, uint durationMs, CtEasing easing);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)] public static extern IntPtr ct_animation_scroll(IntPtr widget, float to, uint durationMs, CtEasing easing);
}

public static class CetusLibrary
{
    public static void Initialize() => Native.Check(Native.ct_initialize());
    public static void Shutdown() => Native.ct_shutdown();
    public static uint Version => Native.ct_version();
    public static bool Available(Backend backend) => Native.ct_backend_available(backend) != 0;
}

public sealed class Instance : IDisposable
{
    private IntPtr _handle;
    public Instance(Backend backend = Backend.Auto)
    {
        Native.Check(Native.ct_instance_create(backend, out _handle));
    }
    public Backend Backend => Native.ct_instance_backend(_handle);
    public string BackendName
    {
        get
        {
            IntPtr p = Native.ct_instance_backend_name(_handle);
            return p == IntPtr.Zero ? "unknown" : Marshal.PtrToStringAnsi(p) ?? "unknown";
        }
    }
    public IntPtr Handle => _handle;
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_instance_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class Window : IDisposable
{
    private IntPtr _handle;
    public Window(uint width, uint height, string title, WindowFlags flags = WindowFlags.Default)
    {
        IntPtr t = Marshal.StringToHGlobalAnsi(title);
        try
        {
            var desc = new WindowDesc { Width = width, Height = height, Title = t };
            Native.Check(Native.ct_window_create_with_flags(ref desc, (uint)flags, out _handle));
        }
        finally { Marshal.FreeHGlobal(t); }
    }
    public void PollEvents() => Native.ct_window_poll_events(_handle);
    public bool ShouldClose => Native.ct_window_should_close(_handle) != 0;
    public bool Frameless { get => Native.ct_window_frameless(_handle) != 0; set => Native.ct_window_set_frameless(_handle, value ? 1 : 0); }
    public bool Fullscreen { get => Native.ct_window_fullscreen(_handle) != 0; set => Native.ct_window_set_fullscreen(_handle, value ? 1 : 0); }
    public IntPtr Handle => _handle;
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_window_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class Device : IDisposable
{
    private IntPtr _handle;
    public Device(Instance instance) => Native.Check(Native.ct_device_create(instance.Handle, out _handle));
    public IntPtr Handle => _handle;
    public void WaitIdle() => Native.ct_device_wait_idle(_handle);
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_device_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class Buffer : IDisposable
{
    private IntPtr _handle;
    public unsafe Buffer(Device device, ReadOnlySpan<byte> data)
    {
        fixed (byte* ptr = data)
        {
            Native.Check(Native.ct_buffer_create(device.Handle, (nuint)data.Length, (IntPtr)ptr, out _handle));
        }
    }
    public unsafe void Update(nuint offset, ReadOnlySpan<byte> data)
    {
        fixed (byte* ptr = data)
        {
            Native.Check(Native.ct_buffer_update(_handle, offset, (IntPtr)ptr, (nuint)data.Length));
        }
    }
    public nuint Length => Native.ct_buffer_size(_handle);
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_buffer_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class Shader : IDisposable
{
    private IntPtr _handle;
    public unsafe Shader(Device device, ReadOnlySpan<byte> vs, ReadOnlySpan<byte> fs, ShaderFormat format)
    {
        fixed (byte* pVs = vs)
        fixed (byte* pFs = fs)
        {
            Native.Check(Native.ct_shader_create(device.Handle, (IntPtr)pVs, (nuint)vs.Length,
                (IntPtr)pFs, (nuint)fs.Length, format, out _handle));
        }
    }
    public IntPtr Handle => _handle;
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_shader_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class Swapchain : IDisposable
{
    private IntPtr _handle;
    public Swapchain(Device device, Window window) => Native.Check(Native.ct_swapchain_create(device.Handle, window.Handle, out _handle));
    public void Begin() => Native.Check(Native.ct_begin_frame(_handle));
    public void Pass(float r, float g, float b, float a) => Native.Check(Native.ct_begin_render_pass(_handle, r, g, b, a));
    public void Bind(Pipeline pipeline) => Native.ct_bind_pipeline(_handle, pipeline.Handle);
    public void Draw(uint vertices, uint instances = 1) => Native.ct_draw(_handle, vertices, instances);
    public unsafe void DrawVertices(Pipeline pipeline, ReadOnlySpan<Vertex> vertices)
    {
        fixed (Vertex* ptr = vertices)
        {
            Native.Check(Native.ct_draw_vertices(_handle, pipeline.Handle, (IntPtr)ptr, (uint)vertices.Length));
        }
    }
    public void EndPass() => Native.ct_end_render_pass(_handle);
    public void Present(bool vsync = true) => Native.Check(Native.ct_end_frame(_handle, vsync ? 1 : 0));
    public IntPtr Handle => _handle;
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_swapchain_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class Object : IDisposable
{
    private IntPtr _handle;
    private readonly bool _owns;
    private readonly Dictionary<int, Native.Slot> _slots = new();

    private Object(IntPtr handle, bool owns) { _handle = handle; _owns = owns; }

    public Object(Object? parent = null, string name = "object")
        : this(Native.ct_object_create(parent?._handle ?? IntPtr.Zero, name), true)
    {
        if (_handle == IntPtr.Zero) throw new CetusException("ct_object_create failed");
    }

    internal static Object FromHandle(IntPtr handle) => new Object(handle, false);

    public IntPtr Handle => _handle;
    public string Name => Marshal.PtrToStringUTF8(Native.ct_object_name(_handle)) ?? "";
    public uint ChildCount => Native.ct_object_child_count(_handle);
    public Object? ChildAt(uint index)
    {
        IntPtr h = Native.ct_object_child_at(_handle, index);
        return h == IntPtr.Zero ? null : FromHandle(h);
    }
    public void SetProperty(string key, string value) => Native.ct_object_set_property(_handle, key, value);
    public string? Property(string key)
    {
        IntPtr p = Native.ct_object_property(_handle, key);
        return p == IntPtr.Zero ? null : Marshal.PtrToStringUTF8(p);
    }
    public void Emit(Signal signal) => Native.ct_object_emit(_handle, (uint)signal);
    public void SetClass(string className) => Native.ct_object_set_class(_handle, className);
    public string ClassName => Marshal.PtrToStringUTF8(Native.ct_object_class_name(_handle)) ?? "";
    public MetaObject? Meta
    {
        get { IntPtr h = Native.ct_object_meta(_handle); return h == IntPtr.Zero ? null : new MetaObject(h); }
    }
    public bool Invoke(string name, string? value = null) => Native.ct_meta_invoke(_handle, name, value) != 0;

    public int Connect(Signal signal, Action<Object, Signal> callback)
    {
        Native.Slot slot = (sender, sig, _) => callback(FromHandle(sender), (Signal)sig);
        int id = Native.ct_object_connect(_handle, (uint)signal, IntPtr.Zero, slot, IntPtr.Zero);
        _slots[id] = slot;
        return id;
    }
    public void Disconnect(Signal signal, int connection)
    {
        Native.ct_object_disconnect(_handle, (uint)signal, connection);
        _slots.Remove(connection);
    }

    public void Dispose()
    {
        if (_handle != IntPtr.Zero) {
            if (_owns) Native.ct_object_destroy(_handle);
            _handle = IntPtr.Zero;
        }
    }
}

public sealed class Style : IDisposable
{
    private IntPtr _handle;
    public Style(Native.StyleTheme theme = Native.StyleTheme.Dark)
    {
        _handle = Native.ct_style_create((uint)theme);
        if (_handle == IntPtr.Zero) throw new CetusException("ct_style_create failed");
    }
    internal Style(IntPtr handle) { _handle = handle; }
    public IntPtr Handle => _handle;
    public void SetColor(Native.ColorRole role, float r, float g, float b, float a)
        => Native.ct_style_set_color(_handle, (uint)role, r, g, b, a);
    public (float, float, float, float) Color(Native.ColorRole role)
    {
        Native.ct_style_color(_handle, (uint)role, out var r, out var g, out var b, out var a);
        return (r, g, b, a);
    }
    public void SetMetrics(float padding, float spacing, float radius)
        => Native.ct_style_set_metrics(_handle, padding, spacing, radius);
    public (float, float, float) Metrics()
    {
        Native.ct_style_metrics(_handle, out var p, out var s, out var r);
        return (p, s, r);
    }
    public float FontSize
    {
        get => Native.ct_style_font_size(_handle);
        set => Native.ct_style_set_font_size(_handle, value);
    }
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_style_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class MetaObject
{
    private readonly IntPtr _handle;
    internal MetaObject(IntPtr handle) { _handle = handle; }
    public static MetaObject? Find(string className)
    {
        IntPtr h = Native.ct_meta_find(className);
        return h == IntPtr.Zero ? null : new MetaObject(h);
    }
    public string Name => Marshal.PtrToStringUTF8(Native.ct_meta_class_name(_handle)) ?? "";
    public int PropertyCount => Native.ct_meta_property_count(_handle);
    public int SignalCount => Native.ct_meta_signal_count(_handle);
    public string PropertyName(int index)
    {
        var prop = Native.ct_meta_property_at(_handle, index);
        return prop.Name == IntPtr.Zero ? "" : Marshal.PtrToStringUTF8(prop.Name) ?? "";
    }
    public Signal SignalAt(int index) => (Signal)Native.ct_meta_signal_at(_handle, index);
}

public sealed class Model : IDisposable
{
    private IntPtr _handle;
    private Model(IntPtr handle, bool owns) { _handle = handle; _owns = owns; }
    private readonly bool _owns;

    public Model(Object? parent = null)
        : this(Native.ct_model_create(parent?.Handle ?? IntPtr.Zero), true)
    {
        if (_handle == IntPtr.Zero) throw new CetusException("ct_model_create failed");
    }
    internal static Model FromHandle(IntPtr handle) => new Model(handle, false);
    public IntPtr Handle => _handle;
    public int RowCount => Native.ct_model_row_count(_handle);
    public int ColumnCount => Native.ct_model_column_count(_handle);
    public string? Data(int row, int column, uint role = 0)
    {
        IntPtr p = Native.ct_model_data(_handle, Native.ct_model_index(row, column), role);
        return p == IntPtr.Zero ? null : Marshal.PtrToStringUTF8(p);
    }
    public void SetData(int row, int column, string value, uint role = 0)
        => Native.ct_model_set_data(_handle, Native.ct_model_index(row, column), role, value);
    public void InsertRows(int row, int count) => Native.ct_model_insert_rows(_handle, row, count);
    public void RemoveRows(int row, int count) => Native.ct_model_remove_rows(_handle, row, count);
    public int ChildCount(Native.ModelIndex parent) => Native.ct_model_row_count_parent(_handle, parent);
    public bool HasChildren(Native.ModelIndex index) => Native.ct_model_has_children(_handle, index) != 0;
    public void SetExpanded(Native.ModelIndex index, bool expanded)
        => Native.ct_model_set_expanded(_handle, index, expanded ? 1 : 0);
    public Native.ModelIndex AppendChild(Native.ModelIndex parent, params string[] values)
    {
        var pointers = new IntPtr[values.Length];
        var allocated = new List<IntPtr>();
        for (int i = 0; i < values.Length; ++i)
        {
            var p = Marshal.StringToHGlobalAnsi(values[i]);
            pointers[i] = p;
            allocated.Add(p);
        }
        var result = Native.ct_model_append_child(_handle, parent, pointers, values.Length);
        foreach (var p in allocated) Marshal.FreeHGlobal(p);
        return result;
    }
    public void SetColumnCount(int columns) => Native.ct_model_set_column_count(_handle, columns);
    public void SetHeader(int column, string text) => Native.ct_model_set_header_data(_handle, column, text);
    public string? Header(int column)
    {
        IntPtr p = Native.ct_model_header_data(_handle, column);
        return p == IntPtr.Zero ? null : Marshal.PtrToStringUTF8(p);
    }
    public void Dispose()
    {
        if (_handle != IntPtr.Zero && _owns) Native.ct_model_destroy(_handle);
        _handle = IntPtr.Zero;
    }
}

public sealed class Delegate : IDisposable
{
    private IntPtr _handle;
    private readonly Native.DelegateDisplay _display;

    public Delegate(Action<Model, Native.ModelIndex, System.Text.StringBuilder> format)
    {
        _display = (model, index, buffer, size, r, g, b, user) =>
        {
            var text = new System.Text.StringBuilder((int)size);
            format(Model.FromHandle(model), index, text);
            byte[] bytes = System.Text.Encoding.UTF8.GetBytes(text.ToString());
            int count = Math.Min(bytes.Length, (int)size - 1);
            Marshal.Copy(bytes, 0, buffer, count);
            Marshal.WriteByte(buffer, count, 0);
        };
        _handle = Native.ct_delegate_create(IntPtr.Zero, _display, IntPtr.Zero);
        if (_handle == IntPtr.Zero) throw new CetusException("ct_delegate_create failed");
    }
    public IntPtr Handle => _handle;
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_delegate_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class Timer : IDisposable
{
    private IntPtr _handle;
    internal Timer(IntPtr handle) { _handle = handle; }
    public void Start() => Native.ct_timer_start(_handle);
    public void Stop() => Native.ct_timer_stop(_handle);
    public int Connect(Action<Object, Signal> callback)
    {
        Native.Slot slot = (sender, sig, _) => callback(Object.FromHandle(sender), (Signal)sig);
        return Native.ct_object_connect(_handle, (uint)Signal.Timeout, IntPtr.Zero, slot, IntPtr.Zero);
    }
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_timer_destroy(_handle); _handle = IntPtr.Zero; } }
}

public sealed class Application : IDisposable
{
    private IntPtr _handle;
    private readonly bool _owns;
    private readonly List<IntPtr> _argvMemory = new();
    private Native.FrameCallback? _frameCallback;

    private Application(IntPtr handle, bool owns) { _handle = handle; _owns = owns; }

    public Application(string name = "Cetus", string[]? args = null)
    {
        var memory = new List<IntPtr>();
        _handle = CreateHandle(name, args ?? Array.Empty<string>(), memory);
        _owns = true;
        _argvMemory.AddRange(memory);
        if (_handle == IntPtr.Zero) throw new CetusException("ct_app_create failed");
    }

    private static IntPtr CreateHandle(string name, string[] args, List<IntPtr> memory)
    {
        IntPtr array = Marshal.AllocHGlobal(Math.Max(1, IntPtr.Size * args.Length));
        for (int i = 0; i < args.Length; ++i)
        {
            IntPtr s = Marshal.StringToHGlobalAnsi(args[i]);
            Marshal.WriteIntPtr(array, i * IntPtr.Size, s);
            memory.Add(s);
        }
        IntPtr handle = Native.ct_app_create(args.Length, array, name);
        Marshal.FreeHGlobal(array);
        return handle;
    }

    internal static Application FromHandle(IntPtr handle) => new Application(handle, false);

    public static Application? Instance
    {
        get { IntPtr h = Native.ct_app_instance(); return h == IntPtr.Zero ? null : FromHandle(h); }
    }
    public IntPtr Handle => _handle;
    public string Name => Native.ct_app_name(_handle) ?? "";
    public int Exec() => Native.ct_app_exec(_handle);
    public void Quit() => Native.ct_app_quit(_handle);
    public void ProcessEvents() => Native.ct_app_process_events(_handle);
    public void AddWindow(Window window) => Native.ct_app_add_window(_handle, window.Handle);
    public void SetStyle(Style style) => Native.ct_app_set_style(_handle, style.Handle);
    public Timer NewTimer(uint intervalMs)
    {
        IntPtr h = Native.ct_timer_create(_handle, intervalMs);
        if (h == IntPtr.Zero) throw new CetusException("ct_timer_create failed");
        return new Timer(h);
    }
    public void SetFrameCallback(Action callback)
    {
        _frameCallback = (_) => callback();
        Native.ct_app_set_frame_callback(_handle, _frameCallback, IntPtr.Zero);
    }
    public void SetClipboard(string text) => Native.ct_app_set_clipboard(_handle, text);
    public string Clipboard => Marshal.PtrToStringUTF8(Native.ct_app_clipboard(_handle)) ?? "";

    public void Dispose()
    {
        if (_handle != IntPtr.Zero && _owns) Native.ct_app_destroy(_handle);
        _handle = IntPtr.Zero;
        foreach (var p in _argvMemory) Marshal.FreeHGlobal(p);
        _argvMemory.Clear();
    }
}

public sealed class Pipeline : IDisposable
{
    private IntPtr _handle;
    public Pipeline(Device device, Swapchain swapchain, Shader shader)
        => Native.Check(Native.ct_pipeline_create(device.Handle, swapchain.Handle, shader.Handle, out _handle));
    public IntPtr Handle => _handle;
    public void Dispose() { if (_handle != IntPtr.Zero) { Native.ct_pipeline_destroy(_handle); _handle = IntPtr.Zero; } }
}


public sealed class CtAnimation : IDisposable
{
    private IntPtr _handle;
    private CtAnimationCallback? _callback; // keep delegate alive
    public IntPtr Handle => _handle;

    public CtAnimation(float from, float to, uint durationMs, CtEasing easing, CtAnimationCallback? callback = null, IntPtr user = default)
    {
        _callback = callback;
        _handle = Native.ct_animation_create(from, to, durationMs, easing, _callback, user);
        if (_handle == IntPtr.Zero) throw new CetusException("ct_animation_create failed");
    }

    private CtAnimation(IntPtr handle) { _handle = handle; }

    public static float Eval(CtEasing easing, float t) => Native.ct_easing_eval(easing, t);

    public static CtAnimation Slider(IntPtr widget, float to, uint durationMs, CtEasing easing)
        => new CtAnimation(Native.ct_animation_slider(widget, to, durationMs, easing));
    public static CtAnimation ProgressBar(IntPtr widget, float to, uint durationMs, CtEasing easing)
        => new CtAnimation(Native.ct_animation_progress_bar(widget, to, durationMs, easing));
    public static CtAnimation Scroll(IntPtr widget, float to, uint durationMs, CtEasing easing)
        => new CtAnimation(Native.ct_animation_scroll(widget, to, durationMs, easing));

    public void Start() => Native.ct_animation_start(_handle);
    public void Stop() => Native.ct_animation_stop(_handle);
    public void Reset() => Native.ct_animation_reset(_handle);
    public bool IsRunning => Native.ct_animation_is_running(_handle) != 0;
    public bool Tick(uint dtMs) => Native.ct_animation_tick(_handle, dtMs) != 0;
    public float Value => Native.ct_animation_value(_handle);
    public float Progress => Native.ct_animation_progress(_handle);
    public uint ElapsedMs => Native.ct_animation_elapsed(_handle);
    public bool Loop { set => Native.ct_animation_set_loop(_handle, value ? 1 : 0); }
    public bool PingPong { set => Native.ct_animation_set_pingpong(_handle, value ? 1 : 0); }
    public CtEasing Easing { set => Native.ct_animation_set_easing(_handle, value); }
    public uint DurationMs { set => Native.ct_animation_set_duration(_handle, value); }
    public void SetRange(float from, float to) => Native.ct_animation_set_range(_handle, from, to);
    public void SetCallback(CtAnimationCallback? callback, IntPtr user = default) { _callback = callback; Native.ct_animation_set_callback(_handle, _callback, user); }

    public static void UpdateAll(uint dtMs) => Native.ct_animation_update_all(dtMs);
    public static uint Count => Native.ct_animation_count();

    public void Dispose()
    {
        if (_handle != IntPtr.Zero) { Native.ct_animation_destroy(_handle); _handle = IntPtr.Zero; }
        _callback = null;
    }
}

