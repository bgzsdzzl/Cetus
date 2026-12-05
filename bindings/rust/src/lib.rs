//! Safe and raw Rust bindings for the Cetus RHI UI library.
#![allow(non_camel_case_types)]

use std::ffi::{CStr, CString};
use std::fmt;
use std::os::raw::{c_char, c_float, c_int, c_uint, c_void};
use std::ptr;

pub type CtResult = u32;
pub const CT_OK: CtResult = 0;

#[repr(u32)]
#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub enum Backend {
    Auto = 0,
    Vulkan = 1,
    D3D12 = 2,
    Metal = 3,
    OpenGL = 4,
}

#[repr(u32)]
#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub enum ShaderFormat {
    Spv = 0,
    Dxil = 1,
}

#[repr(C)]
pub struct CtInstanceImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtDeviceImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtWindowImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtSwapchainImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtBufferImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtShaderImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtPipelineImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtTextureImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtRenderTargetImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtCameraImpl { _p: [u8; 0] }
#[repr(C)]
pub struct CtMeshImpl { _p: [u8; 0] }
#[repr(C)]
pub struct Vertex3D {
    pub x: f32, pub y: f32, pub z: f32,
    pub r: f32, pub g: f32, pub b: f32, pub a: f32,
    pub u: f32, pub v: f32,
}

pub type CtInstance = *mut CtInstanceImpl;
pub type CtDevice = *mut CtDeviceImpl;
pub type CtWindow = *mut CtWindowImpl;
pub type CtSwapchain = *mut CtSwapchainImpl;
pub type CtShader = *mut CtShaderImpl;
pub type CtPipeline = *mut CtPipelineImpl;
pub type CtTexture = *mut CtTextureImpl;
pub type CtRenderTarget = *mut CtRenderTargetImpl;
pub type CtRenderTargetTexture = CtTexture;
pub type CtCamera = *mut CtCameraImpl;
pub type CtMesh = *mut CtMeshImpl;
#[repr(C)]
pub struct CtApplicationImpl { _p: [u8; 0] }
pub type CtApplication = *mut CtApplicationImpl;
pub type CtFrameCallback = extern "C" fn(*mut c_void);

#[repr(C)]
pub struct CtStyleImpl { _p: [u8; 0] }
pub type CtStyle = *mut CtStyleImpl;

#[repr(u32)]
#[derive(Copy, Clone)]
pub enum StyleTheme { Dark = 0, Light = 1 }

#[repr(u32)]
#[derive(Copy, Clone)]
pub enum ColorRole {
    Window = 0, WindowText = 1, Base = 2, Text = 3, Button = 4,
    ButtonText = 5, Highlight = 6, HighlightText = 7, Border = 8, Disabled = 9,
}

#[repr(C)]
pub struct CtMetaObjectImpl { _p: [u8; 0] }
pub type CtMetaObject = *mut CtMetaObjectImpl;

#[repr(C)]
#[derive(Copy, Clone)]
pub struct MetaProperty {
    pub name: *const c_char,
    pub kind: u32,
    pub readable: c_int,
    pub writable: c_int,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct ModelIndex {
    pub row: c_int,
    pub column: c_int,
    pub internal: *mut c_void,
}

#[repr(u32)]
#[derive(Copy, Clone)]
pub enum ItemRole { Display = 0, Edit = 1, ToolTip = 2 }

pub type CtModel = CtObject;
pub type CtDelegateDisplay = extern "C" fn(CtModel, ModelIndex, *mut c_char, usize,
                                           *mut f32, *mut f32, *mut f32, *mut c_void);

pub type CtBuffer = *mut CtBufferImpl;

#[repr(C)]
pub struct CtObjectImpl { _p: [u8; 0] }
pub type CtObject = *mut CtObjectImpl;
pub type CtSlot = extern "C" fn(CtObject, u32, *mut c_void);

#[repr(u32)]
#[derive(Copy, Clone, Debug)]
pub enum Signal {
    Destroyed = 0,
    Clicked = 1,
    ValueChanged = 2,
    TextChanged = 3,
    Toggled = 4,
    CurrentIndexChanged = 5,
    Resized = 6,
    Closed = 7,
    Timeout = 8,
}

#[repr(C)]
#[derive(Copy, Clone)]
pub struct CtWindowDesc {
    pub width: u32,
    pub height: u32,
    pub title: *const c_char,
}

pub const CT_OPENGL_AUTO: u32 = 0;
pub const CT_OPENGL_33: u32 = 33;
pub const CT_OPENGL_46: u32 = 46;
pub const CT_WINDOW_DEFAULT: u32 = 0;
pub const CT_WINDOW_FRAMELESS: u32 = 1;
pub const CT_WINDOW_FULLSCREEN: u32 = 2;

#[repr(C)]
#[derive(Copy, Clone, Debug)]
pub struct Vertex {
    pub x: f32,
    pub y: f32,
    pub r: f32,
    pub g: f32,
    pub b: f32,
    pub a: f32,
    pub u: f32,
    pub v: f32,
}

/* ---- animation (Cetus `animation.h`) ---- */
#[repr(C)]
pub struct CtAnimationImpl { _p: [u8; 0] }
pub type CtAnimation = *mut CtAnimationImpl;

#[repr(u32)]
#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub enum Easing {
    Linear = 0,
    EaseInQuad = 1,
    EaseOutQuad = 2,
    EaseInOutQuad = 3,
    EaseInCubic = 4,
    EaseOutCubic = 5,
    EaseInOutCubic = 6,
    EaseInSine = 7,
    EaseOutSine = 8,
    EaseInOutSine = 9,
    EaseInExpo = 10,
    EaseOutExpo = 11,
    EaseOutBack = 12,
    EaseOutElastic = 13,
    EaseOutBounce = 14,
    Spring = 15,
}
pub const CT_EASING_COUNT: u32 = 16;

pub type CtAnimationCallback = extern "C" fn(CtAnimation, c_float, *mut c_void);

extern "C" {
    pub fn ct_initialize() -> CtResult;
    pub fn ct_shutdown();
    pub fn ct_version() -> c_uint;
    pub fn ct_version_string() -> *const c_char;
    pub fn ct_last_error() -> *const c_char;
    pub fn ct_backend_available(backend: Backend) -> c_int;

    pub fn ct_instance_create(backend: Backend, out: *mut CtInstance) -> CtResult;
    pub fn ct_instance_create_with_opengl_version(backend: Backend, version: u32, out: *mut CtInstance) -> CtResult;
    pub fn ct_opengl_version(instance: CtInstance) -> u32;
    pub fn ct_device_opengl_version(device: CtDevice) -> u32;
    pub fn ct_instance_destroy(instance: CtInstance);
    pub fn ct_instance_backend(instance: CtInstance) -> Backend;
    pub fn ct_instance_backend_name(instance: CtInstance) -> *const c_char;

    pub fn ct_window_create(desc: *const CtWindowDesc, out: *mut CtWindow) -> CtResult;
    pub fn ct_window_create_with_flags(desc: *const CtWindowDesc, flags: u32, out: *mut CtWindow) -> CtResult;
    pub fn ct_window_destroy(window: CtWindow);
    pub fn ct_window_set_frameless(window: CtWindow, frameless: c_int);
    pub fn ct_window_frameless(window: CtWindow) -> c_int;
    pub fn ct_window_set_fullscreen(window: CtWindow, fullscreen: c_int);
    pub fn ct_window_fullscreen(window: CtWindow) -> c_int;
    pub fn ct_window_poll_events(window: CtWindow);
    pub fn ct_window_should_close(window: CtWindow) -> c_int;
    pub fn ct_window_native_handle(window: CtWindow) -> *mut c_void;
    pub fn ct_window_width(window: CtWindow) -> u32;
    pub fn ct_window_height(window: CtWindow) -> u32;

    pub fn ct_device_create(instance: CtInstance, out: *mut CtDevice) -> CtResult;
    pub fn ct_device_destroy(device: CtDevice);
    pub fn ct_device_wait_idle(device: CtDevice);
    pub fn ct_buffer_create(device: CtDevice, size: usize, data: *const c_void,
                            out: *mut CtBuffer) -> CtResult;
    pub fn ct_buffer_destroy(buffer: CtBuffer);
    pub fn ct_buffer_update(buffer: CtBuffer, offset: usize, data: *const c_void,
                            size: usize) -> CtResult;
    pub fn ct_buffer_size(buffer: CtBuffer) -> usize;

    pub fn ct_object_create(parent: CtObject, name: *const c_char) -> CtObject;
    pub fn ct_object_destroy(object: CtObject);
    pub fn ct_object_set_parent(object: CtObject, parent: CtObject);
    pub fn ct_object_parent(object: CtObject) -> CtObject;
    pub fn ct_object_child_count(object: CtObject) -> u32;
    pub fn ct_object_child_at(object: CtObject, index: u32) -> CtObject;
    pub fn ct_object_name(object: CtObject) -> *const c_char;
    pub fn ct_object_connect(sender: CtObject, signal: u32, receiver: CtObject,
                             slot: CtSlot, user: *mut c_void) -> c_int;
    pub fn ct_object_disconnect(sender: CtObject, signal: u32, connection: c_int);
    pub fn ct_object_emit(sender: CtObject, signal: u32);
    pub fn ct_object_set_property(object: CtObject, key: *const c_char, value: *const c_char);
    pub fn ct_object_property(object: CtObject, key: *const c_char) -> *const c_char;

    pub fn ct_app_create(argc: c_int, argv: *const *const c_char, name: *const c_char) -> CtApplication;
    pub fn ct_app_destroy(app: CtApplication);
    pub fn ct_app_instance() -> CtApplication;
    pub fn ct_app_name(app: CtApplication) -> *const c_char;
    pub fn ct_app_exec(app: CtApplication) -> c_int;
    pub fn ct_app_quit(app: CtApplication);
    pub fn ct_app_process_events(app: CtApplication);
    pub fn ct_app_add_window(app: CtApplication, window: CtWindow);
    pub fn ct_app_set_frame_callback(app: CtApplication, cb: CtFrameCallback, user: *mut c_void);
    pub fn ct_timer_create(app: CtApplication, interval_ms: u32) -> CtObject;
    pub fn ct_timer_destroy(timer: CtObject);
    pub fn ct_timer_start(timer: CtObject);
    pub fn ct_timer_stop(timer: CtObject);
    pub fn ct_app_set_clipboard(app: CtApplication, text: *const c_char);
    pub fn ct_app_clipboard(app: CtApplication) -> *const c_char;

    pub fn ct_model_create(parent: CtObject) -> CtModel;
    pub fn ct_model_destroy(model: CtModel);
    pub fn ct_model_row_count(model: CtModel) -> c_int;
    pub fn ct_model_column_count(model: CtModel) -> c_int;
    pub fn ct_model_data(model: CtModel, index: ModelIndex, role: ItemRole) -> *const c_char;
    pub fn ct_model_set_data(model: CtModel, index: ModelIndex, role: ItemRole, value: *const c_char);
    pub fn ct_model_insert_rows(model: CtModel, row: c_int, count: c_int);
    pub fn ct_model_remove_rows(model: CtModel, row: c_int, count: c_int);
    pub fn ct_model_index(row: c_int, column: c_int) -> ModelIndex;
    pub fn ct_model_index_parent(row: c_int, column: c_int, parent: ModelIndex) -> ModelIndex;
    pub fn ct_model_parent(index: ModelIndex) -> ModelIndex;
    pub fn ct_model_row_count_parent(model: CtModel, parent: ModelIndex) -> c_int;
    pub fn ct_model_has_children(model: CtModel, index: ModelIndex) -> c_int;
    pub fn ct_model_set_expanded(model: CtModel, index: ModelIndex, expanded: c_int);
    pub fn ct_model_is_expanded(model: CtModel, index: ModelIndex) -> c_int;
    pub fn ct_model_append_child(model: CtModel, parent: ModelIndex,
                                 values: *const *const c_char, count: c_int) -> ModelIndex;
    pub fn ct_model_set_column_count(model: CtModel, columns: c_int);
    pub fn ct_model_set_header_data(model: CtModel, column: c_int, text: *const c_char);
    pub fn ct_model_header_data(model: CtModel, column: c_int) -> *const c_char;
    pub fn ct_delegate_create(parent: CtObject, display: CtDelegateDisplay, user: *mut c_void) -> CtObject;
    pub fn ct_delegate_destroy(delegate: CtObject);
    pub fn ct_table_view_set_delegate(view: CtObject, delegate: CtObject);
    pub fn ct_table_view_current_column(view: CtObject) -> c_int;

    pub fn ct_meta_find(class_name: *const c_char) -> CtMetaObject;
    pub fn ct_meta_class_name(meta: CtMetaObject) -> *const c_char;
    pub fn ct_meta_property_count(meta: CtMetaObject) -> c_int;
    pub fn ct_meta_property_at(meta: CtMetaObject, index: c_int) -> MetaProperty;
    pub fn ct_meta_signal_count(meta: CtMetaObject) -> c_int;
    pub fn ct_meta_signal_at(meta: CtMetaObject, index: c_int) -> u32;
    pub fn ct_object_set_class(object: CtObject, class_name: *const c_char);
    pub fn ct_object_meta(object: CtObject) -> CtMetaObject;
    pub fn ct_object_class_name(object: CtObject) -> *const c_char;
    pub fn ct_meta_invoke(object: CtObject, name: *const c_char, value: *const c_char) -> c_int;

    pub fn ct_style_create(theme: u32) -> CtStyle;
    pub fn ct_style_destroy(style: CtStyle);
    pub fn ct_style_set_color(style: CtStyle, role: u32, r: f32, g: f32, b: f32, a: f32);
    pub fn ct_style_color(style: CtStyle, role: u32, r: *mut f32, g: *mut f32, b: *mut f32, a: *mut f32) -> c_int;
    pub fn ct_style_set_metrics(style: CtStyle, padding: f32, spacing: f32, radius: f32);
    pub fn ct_style_metrics(style: CtStyle, padding: *mut f32, spacing: *mut f32, radius: *mut f32);
    pub fn ct_style_set_font_size(style: CtStyle, size: f32);
    pub fn ct_style_font_size(style: CtStyle) -> f32;
    pub fn ct_app_set_style(app: CtApplication, style: CtStyle);
    pub fn ct_app_style(app: CtApplication) -> CtStyle;

    pub fn ct_swapchain_create(device: CtDevice, window: CtWindow, out: *mut CtSwapchain) -> CtResult;
    pub fn ct_swapchain_destroy(swapchain: CtSwapchain);
    pub fn ct_swapchain_get_size(swapchain: CtSwapchain, width: *mut u32, height: *mut u32);

    pub fn ct_shader_create(device: CtDevice, vs: *const c_void, vs_len: usize,
                            fs: *const c_void, fs_len: usize, format: ShaderFormat,
                            out: *mut CtShader) -> CtResult;
    pub fn ct_shader_destroy(shader: CtShader);
    pub fn ct_pipeline_create(device: CtDevice, swapchain: CtSwapchain, shader: CtShader,
                              out: *mut CtPipeline) -> CtResult;
    pub fn ct_pipeline_destroy(pipeline: CtPipeline);

    pub fn ct_texture_create(device: CtDevice, width: u32, height: u32,
                             pixels: *const c_void, out: *mut CtTexture) -> CtResult;
    pub fn ct_texture_destroy(texture: CtTexture);
    pub fn ct_texture_update(texture: CtTexture, pixels: *const c_void) -> CtResult;
    pub fn ct_bind_texture(swapchain: CtSwapchain, texture: CtTexture);

    pub fn ct_begin_frame(swapchain: CtSwapchain) -> CtResult;
    pub fn ct_begin_render_pass(swapchain: CtSwapchain, r: c_float, g: c_float, b: c_float, a: c_float) -> CtResult;
    pub fn ct_bind_pipeline(swapchain: CtSwapchain, pipeline: CtPipeline);
    pub fn ct_draw(swapchain: CtSwapchain, vertices: u32, instances: u32);
    pub fn ct_draw_vertices(swapchain: CtSwapchain, pipeline: CtPipeline,
                            vertices: *const Vertex, count: u32) -> CtResult;
    pub fn ct_post_process(swapchain: CtSwapchain, pipeline: CtPipeline, source: CtTexture) -> CtResult;
    pub fn ct_post_process_builtin(device: CtDevice, swapchain: CtSwapchain, source: CtRenderTarget, effect: u32) -> CtResult;
    pub fn ct_pipeline_create_for_target(device: CtDevice, target: CtRenderTarget, shader: CtShader,
                                         use3d: c_int, depth_test: c_int, out: *mut CtPipeline) -> CtResult;
    pub fn ct_render_target_create(device: CtDevice, swapchain: CtSwapchain, width: u32, height: u32, out: *mut CtRenderTarget) -> CtResult;
    pub fn ct_render_target_create_with_depth(device: CtDevice, swapchain: CtSwapchain, width: u32, height: u32,
                                              depth: c_int, out: *mut CtRenderTarget) -> CtResult;
    pub fn ct_render_target_destroy(target: CtRenderTarget);
    pub fn ct_render_target_get_size(target: CtRenderTarget, width: *mut u32, height: *mut u32);
    pub fn ct_render_target_read_pixels(target: CtRenderTarget, pixels: *mut c_void) -> CtResult;
    pub fn ct_render_target_texture(target: CtRenderTarget) -> CtRenderTargetTexture;
    pub fn ct_render_target_begin(target: CtRenderTarget, r: c_float, g: c_float, b: c_float, a: c_float) -> CtResult;
    pub fn ct_render_target_bind_pipeline(target: CtRenderTarget, pipeline: CtPipeline);
    pub fn ct_render_target_bind_texture(target: CtRenderTarget, texture: CtTexture);
    pub fn ct_render_target_draw(target: CtRenderTarget, vertices: u32, instances: u32);
    pub fn ct_render_target_draw_vertices(target: CtRenderTarget, pipeline: CtPipeline, vertices: *const Vertex, count: u32) -> CtResult;
    pub fn ct_render_target_draw_vertices3d(target: CtRenderTarget, pipeline: CtPipeline, vertices: *const Vertex3D, count: u32) -> CtResult;
    pub fn ct_camera_create() -> CtCamera;
    pub fn ct_camera_destroy(camera: CtCamera);
    pub fn ct_camera_set_perspective(camera: CtCamera, fov_y: c_float, aspect: c_float, near_z: c_float, far_z: c_float);
    pub fn ct_camera_look_at(camera: CtCamera, eye_x: c_float, eye_y: c_float, eye_z: c_float,
                             target_x: c_float, target_y: c_float, target_z: c_float,
                             up_x: c_float, up_y: c_float, up_z: c_float);
    pub fn ct_mesh_create() -> CtMesh;
    pub fn ct_mesh_destroy(mesh: CtMesh);
    pub fn ct_mesh_set_vertices(mesh: CtMesh, vertices: *const Vertex3D, count: u32) -> CtResult;
    pub fn ct_mesh_set_indices(mesh: CtMesh, indices: *const u32, count: u32) -> CtResult;
    pub fn ct_mesh_vertex_count(mesh: CtMesh) -> u32;
    pub fn ct_mesh_index_count(mesh: CtMesh) -> u32;
    pub fn ct_mesh_draw(mesh: CtMesh, swapchain: CtSwapchain, pipeline: CtPipeline, camera: CtCamera) -> CtResult;
    pub fn ct_mesh_draw_indexed(mesh: CtMesh, target: CtRenderTarget, pipeline: CtPipeline, camera: CtCamera) -> CtResult;
    pub fn ct_render_target_end(target: CtRenderTarget);
    pub fn ct_end_post_process(swapchain: CtSwapchain) -> CtResult;
    pub fn ct_end_render_pass(swapchain: CtSwapchain);
    pub fn ct_end_frame(swapchain: CtSwapchain, vsync: c_int) -> CtResult;

    /* ---- animation ---- */
    pub fn ct_easing_eval(easing: Easing, t: c_float) -> c_float;
    pub fn ct_animation_create(from: c_float, to: c_float, durationMs: c_uint, easing: Easing,
                               callback: Option<CtAnimationCallback>, user: *mut c_void) -> CtAnimation;
    pub fn ct_animation_destroy(anim: CtAnimation);
    pub fn ct_animation_set_callback(anim: CtAnimation, callback: Option<CtAnimationCallback>, user: *mut c_void);
    pub fn ct_animation_set_range(anim: CtAnimation, from: c_float, to: c_float);
    pub fn ct_animation_set_duration(anim: CtAnimation, durationMs: c_uint);
    pub fn ct_animation_set_easing(anim: CtAnimation, easing: Easing);
    pub fn ct_animation_set_loop(anim: CtAnimation, loop_: c_int);
    pub fn ct_animation_set_pingpong(anim: CtAnimation, pingpong: c_int);
    pub fn ct_animation_start(anim: CtAnimation);
    pub fn ct_animation_stop(anim: CtAnimation);
    pub fn ct_animation_reset(anim: CtAnimation);
    pub fn ct_animation_is_running(anim: CtAnimation) -> c_int;
    pub fn ct_animation_tick(anim: CtAnimation, dtMs: c_uint) -> c_int;
    pub fn ct_animation_value(anim: CtAnimation) -> c_float;
    pub fn ct_animation_progress(anim: CtAnimation) -> c_float;
    pub fn ct_animation_elapsed(anim: CtAnimation) -> c_uint;
    pub fn ct_animation_update_all(dtMs: c_uint);
    pub fn ct_animation_count() -> c_uint;
    pub fn ct_animation_slider(widget: CtObject, to: c_float, durationMs: c_uint, easing: Easing) -> CtAnimation;
    pub fn ct_animation_progress_bar(widget: CtObject, to: c_float, durationMs: c_uint, easing: Easing) -> CtAnimation;
    pub fn ct_animation_scroll(widget: CtObject, to: c_float, durationMs: c_uint, easing: Easing) -> CtAnimation;
}

#[derive(Debug)]
pub struct Error(pub String);
impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result { f.write_str(&self.0) }
}
impl std::error::Error for Error {}

pub fn last_error() -> String {
    unsafe {
        let p = ct_last_error();
        if p.is_null() { "unknown error".into() } else { CStr::from_ptr(p).to_string_lossy().into_owned() }
    }
}

fn result(code: CtResult) -> Result<(), Error> {
    if code == CT_OK { Ok(()) } else { Err(Error(last_error())) }
}

pub fn initialize() -> Result<(), Error> { result(unsafe { ct_initialize() }) }
pub fn shutdown() { unsafe { ct_shutdown() } }
pub fn version() -> u32 { unsafe { ct_version() } }
pub fn backend_available(backend: Backend) -> bool { unsafe { ct_backend_available(backend) != 0 } }

pub struct Instance(CtInstance);
impl Instance {
    pub fn new(backend: Backend) -> Result<Self, Error> {
        let mut h = ptr::null_mut();
        result(unsafe { ct_instance_create(backend, &mut h) })?;
        Ok(Self(h))
    }
    pub fn backend(&self) -> Backend { unsafe { ct_instance_backend(self.0) } }
    pub fn name(&self) -> String {
        unsafe { CStr::from_ptr(ct_instance_backend_name(self.0)).to_string_lossy().into_owned() }
    }
    pub fn raw(&self) -> CtInstance { self.0 }
}
impl Drop for Instance { fn drop(&mut self) { unsafe { ct_instance_destroy(self.0) } } }

pub struct Window(CtWindow);
impl Window {
    pub fn new(width: u32, height: u32, title: &str) -> Result<Self, Error> {
        let title = CString::new(title).map_err(|e| Error(e.to_string()))?;
        let desc = CtWindowDesc { width, height, title: title.as_ptr() };
        let mut h = ptr::null_mut();
        result(unsafe { ct_window_create(&desc, &mut h) })?;
        Ok(Self(h))
    }
    pub fn poll(&self) { unsafe { ct_window_poll_events(self.0) } }
    pub fn should_close(&self) -> bool { unsafe { ct_window_should_close(self.0) != 0 } }
    pub fn raw(&self) -> CtWindow { self.0 }
}
impl Drop for Window { fn drop(&mut self) { unsafe { ct_window_destroy(self.0) } } }

pub struct Device(CtDevice);
impl Device {
    pub fn new(instance: &Instance) -> Result<Self, Error> {
        let mut h = ptr::null_mut();
        result(unsafe { ct_device_create(instance.raw(), &mut h) })?;
        Ok(Self(h))
    }
    pub fn raw(&self) -> CtDevice { self.0 }
    pub fn wait_idle(&self) { unsafe { ct_device_wait_idle(self.0) } }
}
impl Drop for Device { fn drop(&mut self) { unsafe { ct_device_destroy(self.0) } } }

pub struct Buffer(CtBuffer);
impl Buffer {
    pub fn new(device: &Device, data: &[u8]) -> Result<Self, Error> {
        let mut h = ptr::null_mut();
        result(unsafe { ct_buffer_create(device.raw(), data.len(), data.as_ptr() as *const c_void, &mut h) })?;
        Ok(Self(h))
    }
    pub fn update(&self, offset: usize, data: &[u8]) -> Result<(), Error> {
        result(unsafe { ct_buffer_update(self.0, offset, data.as_ptr() as *const c_void, data.len()) })
    }
    pub fn len(&self) -> usize { unsafe { ct_buffer_size(self.0) } }
}
impl Drop for Buffer { fn drop(&mut self) { unsafe { ct_buffer_destroy(self.0) } } }

extern "C" fn signal_trampoline(sender: CtObject, signal: u32, user: *mut c_void) {
    unsafe {
        let callback = &mut *(user as *mut Box<dyn FnMut(CtObject, u32)>);
        callback(sender, signal);
    }
}

pub struct Object(CtObject);
impl Object {
    pub fn new(parent: Option<&Object>, name: &str) -> Result<Self, Error> {
        let name = CString::new(name).map_err(|e| Error(e.to_string()))?;
        let handle = unsafe {
            ct_object_create(parent.map(|p| p.0).unwrap_or(ptr::null_mut()), name.as_ptr())
        };
        if handle.is_null() { Err(Error("ct_object_create failed".into())) } else { Ok(Self(handle)) }
    }
    pub fn raw(&self) -> CtObject { self.0 }
    pub fn name(&self) -> String {
        unsafe {
            let p = ct_object_name(self.0);
            if p.is_null() { String::new() } else { CStr::from_ptr(p).to_string_lossy().into_owned() }
        }
    }
    pub fn set_property(&self, key: &str, value: &str) {
        let key = CString::new(key).unwrap();
        let value = CString::new(value).unwrap();
        unsafe { ct_object_set_property(self.0, key.as_ptr(), value.as_ptr()) }
    }
    pub fn property(&self, key: &str) -> Option<String> {
        let key = CString::new(key).unwrap();
        unsafe {
            let p = ct_object_property(self.0, key.as_ptr());
            if p.is_null() { None } else { Some(CStr::from_ptr(p).to_string_lossy().into_owned()) }
        }
    }
    pub fn emit(&self, signal: Signal) { unsafe { ct_object_emit(self.0, signal as u32) } }
    pub fn set_class(&self, class_name: &str) {
        let name = CString::new(class_name).unwrap();
        unsafe { ct_object_set_class(self.0, name.as_ptr()) }
    }
    pub fn class_name(&self) -> String {
        unsafe {
            let p = ct_object_class_name(self.0);
            if p.is_null() { String::new() } else { CStr::from_ptr(p).to_string_lossy().into_owned() }
        }
    }
    pub fn meta(&self) -> Option<MetaObject> {
        let handle = unsafe { ct_object_meta(self.0) };
        if handle.is_null() { None } else { Some(MetaObject(handle)) }
    }
    pub fn connect<F>(&self, signal: Signal, callback: F) -> i32
    where F: FnMut(CtObject, u32) + 'static {
        let boxed: Box<dyn FnMut(CtObject, u32)> = Box::new(callback);
        let user = Box::into_raw(Box::new(boxed)) as *mut c_void;
        unsafe { ct_object_connect(self.0, signal as u32, ptr::null_mut(), signal_trampoline, user) }
    }
    pub fn invoke(&self, name: &str, value: Option<&str>) -> bool {
        let name = CString::new(name).unwrap();
        let value = value.map(|v| CString::new(v).unwrap());
        unsafe {
            ct_meta_invoke(self.0, name.as_ptr(), value.map(|v| v.as_ptr()).unwrap_or(ptr::null())) != 0
        }
    }
}

pub struct MetaObject(CtMetaObject);
impl MetaObject {
    pub fn find(class_name: &str) -> Option<Self> {
        let name = CString::new(class_name).unwrap();
        let handle = unsafe { ct_meta_find(name.as_ptr()) };
        if handle.is_null() { None } else { Some(Self(handle)) }
    }
    pub fn name(&self) -> String {
        unsafe {
            let p = ct_meta_class_name(self.0);
            if p.is_null() { String::new() } else { CStr::from_ptr(p).to_string_lossy().into_owned() }
        }
    }
    pub fn properties(&self) -> Vec<(String, u32)> {
        unsafe {
            let count = ct_meta_property_count(self.0);
            (0..count).map(|i| {
                let p = ct_meta_property_at(self.0, i);
                let name = if p.name.is_null() { String::new() }
                           else { CStr::from_ptr(p.name).to_string_lossy().into_owned() };
                (name, p.kind)
            }).collect()
        }
    }
    pub fn signals(&self) -> Vec<u32> {
        unsafe {
            let count = ct_meta_signal_count(self.0);
            (0..count).map(|i| ct_meta_signal_at(self.0, i)).collect()
        }
    }
}
impl Drop for Object { fn drop(&mut self) { unsafe { ct_object_destroy(self.0) } } }

extern "C" fn frame_trampoline(user: *mut c_void) {
    unsafe {
        let callback = &mut *(user as *mut Box<dyn FnMut()>);
        callback();
    }
}

pub struct Timer(CtObject);
impl Timer {
    pub fn start(&self) { unsafe { ct_timer_start(self.0) } }
    pub fn stop(&self) { unsafe { ct_timer_stop(self.0) } }
    pub fn connect<F>(&self, callback: F) -> i32
    where F: FnMut(CtObject, u32) + 'static {
        let boxed: Box<dyn FnMut(CtObject, u32)> = Box::new(callback);
        let user = Box::into_raw(Box::new(boxed)) as *mut c_void;
        unsafe { ct_object_connect(self.0, Signal::Timeout as u32, ptr::null_mut(), signal_trampoline, user) }
    }
}
impl Drop for Timer { fn drop(&mut self) { unsafe { ct_timer_destroy(self.0) } } }

pub struct Application(CtApplication);
impl Application {
    pub fn new(args: &[String], name: &str) -> Result<Self, Error> {
        let name = CString::new(name).map_err(|e| Error(e.to_string()))?;
        let cstrings: Vec<CString> = args.iter().map(|a| CString::new(a.as_str()).unwrap()).collect();
        let pointers: Vec<*const c_char> = cstrings.iter().map(|s| s.as_ptr()).collect();
        let handle = unsafe {
            ct_app_create(pointers.len() as c_int, pointers.as_ptr(), name.as_ptr())
        };
        if handle.is_null() { Err(Error("ct_app_create failed".into())) } else { Ok(Self(handle)) }
    }
    pub fn raw(&self) -> CtApplication { self.0 }
    pub fn name(&self) -> String {
        unsafe {
            let p = ct_app_name(self.0);
            if p.is_null() { String::new() } else { CStr::from_ptr(p).to_string_lossy().into_owned() }
        }
    }
    pub fn exec(&self) -> i32 { unsafe { ct_app_exec(self.0) } }
    pub fn quit(&self) { unsafe { ct_app_quit(self.0) } }
    pub fn process_events(&self) { unsafe { ct_app_process_events(self.0) } }
    pub fn add_window(&self, window: &Window) { unsafe { ct_app_add_window(self.0, window.raw()) } }
    pub fn set_style(&self, style: &Style) { unsafe { ct_app_set_style(self.0, style.raw()) } }
    pub fn timer(&self, interval_ms: u32) -> Option<Timer> {
        let handle = unsafe { ct_timer_create(self.0, interval_ms) };
        if handle.is_null() { None } else { Some(Timer(handle)) }
    }
    pub fn set_frame_callback<F>(&self, callback: F)
    where F: FnMut() + 'static {
        let boxed: Box<dyn FnMut()> = Box::new(callback);
        let user = Box::into_raw(Box::new(boxed)) as *mut c_void;
        unsafe { ct_app_set_frame_callback(self.0, frame_trampoline, user) }
    }
    pub fn set_clipboard(&self, text: &str) {
        let text = CString::new(text).unwrap();
        unsafe { ct_app_set_clipboard(self.0, text.as_ptr()) }
    }
    pub fn clipboard(&self) -> String {
        unsafe {
            let p = ct_app_clipboard(self.0);
            if p.is_null() { String::new() } else { CStr::from_ptr(p).to_string_lossy().into_owned() }
        }
    }
}
impl Drop for Application { fn drop(&mut self) { unsafe { ct_app_destroy(self.0) } } }

pub struct Style(CtStyle);
impl Style {
    pub fn new(theme: StyleTheme) -> Self {
        Self(unsafe { ct_style_create(theme as u32) })
    }
    pub fn raw(&self) -> CtStyle { self.0 }
    pub fn set_color(&self, role: ColorRole, r: f32, g: f32, b: f32, a: f32) {
        unsafe { ct_style_set_color(self.0, role as u32, r, g, b, a) }
    }
    pub fn color(&self, role: ColorRole) -> (f32, f32, f32, f32) {
        let mut result = (0.0f32, 0.0f32, 0.0f32, 0.0f32);
        unsafe {
            ct_style_color(self.0, role as u32, &mut result.0, &mut result.1,
                           &mut result.2, &mut result.3);
        }
        result
    }
    pub fn set_metrics(&self, padding: f32, spacing: f32, radius: f32) {
        unsafe { ct_style_set_metrics(self.0, padding, spacing, radius) }
    }
    pub fn metrics(&self) -> (f32, f32, f32) {
        let mut result = (0.0f32, 0.0f32, 0.0f32);
        unsafe { ct_style_metrics(self.0, &mut result.0, &mut result.1, &mut result.2) }
        result
    }
    pub fn set_font_size(&self, size: f32) { unsafe { ct_style_set_font_size(self.0, size) } }
    pub fn font_size(&self) -> f32 { unsafe { ct_style_font_size(self.0) } }
}
impl Drop for Style { fn drop(&mut self) { unsafe { ct_style_destroy(self.0) } } }

pub struct Model(CtModel);
impl Model {
    pub fn new(parent: Option<&Object>) -> Self {
        Self(unsafe { ct_model_create(parent.map(|p| p.raw()).unwrap_or(ptr::null_mut())) })
    }
    pub fn raw(&self) -> CtModel { self.0 }
    pub fn row_count(&self) -> i32 { unsafe { ct_model_row_count(self.0) } }
    pub fn column_count(&self) -> i32 { unsafe { ct_model_column_count(self.0) } }
    pub fn data(&self, row: i32, column: i32, role: ItemRole) -> Option<String> {
        unsafe {
            let p = ct_model_data(self.0, ct_model_index(row, column), role);
            if p.is_null() { None } else { Some(CStr::from_ptr(p).to_string_lossy().into_owned()) }
        }
    }
    pub fn set_data(&self, row: i32, column: i32, role: ItemRole, value: &str) {
        let value = CString::new(value).unwrap();
        unsafe { ct_model_set_data(self.0, ct_model_index(row, column), role, value.as_ptr()) }
    }
    pub fn insert_rows(&self, row: i32, count: i32) { unsafe { ct_model_insert_rows(self.0, row, count) } }
    pub fn remove_rows(&self, row: i32, count: i32) { unsafe { ct_model_remove_rows(self.0, row, count) } }
    pub fn set_column_count(&self, columns: i32) { unsafe { ct_model_set_column_count(self.0, columns) } }
    pub fn set_header(&self, column: i32, text: &str) {
        let text = CString::new(text).unwrap();
        unsafe { ct_model_set_header_data(self.0, column, text.as_ptr()) }
    }
    pub fn child_count(&self, parent: ModelIndex) -> i32 {
        unsafe { ct_model_row_count_parent(self.0, parent) }
    }
    pub fn has_children(&self, index: ModelIndex) -> bool {
        unsafe { ct_model_has_children(self.0, index) != 0 }
    }
    pub fn set_expanded(&self, index: ModelIndex, expanded: bool) {
        unsafe { ct_model_set_expanded(self.0, index, if expanded { 1 } else { 0 }) }
    }
    pub fn append_child(&self, parent: ModelIndex, values: &[&str]) -> ModelIndex {
        let cstrings: Vec<CString> = values.iter().map(|v| CString::new(*v).unwrap()).collect();
        let pointers: Vec<*const c_char> = cstrings.iter().map(|s| s.as_ptr()).collect();
        unsafe { ct_model_append_child(self.0, parent, pointers.as_ptr(), pointers.len() as c_int) }
    }
    pub fn index(&self, row: i32, column: i32) -> ModelIndex {
        unsafe { ct_model_index_parent(row, column, ModelIndex { row: -1, column: 0, internal: ptr::null_mut() }) }
    }
    pub fn header(&self, column: i32) -> Option<String> {
        unsafe {
            let p = ct_model_header_data(self.0, column);
            if p.is_null() { None } else { Some(CStr::from_ptr(p).to_string_lossy().into_owned()) }
        }
    }
}

pub struct Delegate(CtObject);
impl Delegate {
    pub fn new<F>(display: F) -> Self
    where F: FnMut(CtModel, ModelIndex, &mut [u8], &mut f32, &mut f32, &mut f32) + 'static {
        extern "C" fn trampoline(model: CtModel, index: ModelIndex, buffer: *mut c_char, size: usize,
                                 r: *mut f32, g: *mut f32, b: *mut f32, user: *mut c_void) {
            unsafe {
                let callback = &mut *(user as *mut Box<
                    dyn FnMut(CtModel, ModelIndex, &mut [u8], &mut f32, &mut f32, &mut f32)>);
                let slice = std::slice::from_raw_parts_mut(buffer as *mut u8, size);
                callback(model, index, slice, &mut *r, &mut *g, &mut *b);
            }
        }
        let boxed: Box<dyn FnMut(CtModel, ModelIndex, &mut [u8], &mut f32, &mut f32, &mut f32)> = Box::new(display);
        let user = Box::into_raw(Box::new(boxed)) as *mut c_void;
        Self(unsafe { ct_delegate_create(ptr::null_mut(), trampoline, user) })
    }
    pub fn raw(&self) -> CtObject { self.0 }
}
impl Drop for Delegate { fn drop(&mut self) { unsafe { ct_delegate_destroy(self.0) } } }
impl Drop for Model { fn drop(&mut self) { unsafe { ct_model_destroy(self.0) } } }

pub struct Shader(CtShader);
impl Shader {
    pub fn new(device: &Device, vs: &[u8], fs: &[u8], format: ShaderFormat) -> Result<Self, Error> {
        let mut h = ptr::null_mut();
        result(unsafe {
            ct_shader_create(device.raw(), vs.as_ptr() as *const c_void, vs.len(),
                             fs.as_ptr() as *const c_void, fs.len(), format, &mut h)
        })?;
        Ok(Self(h))
    }
    pub fn raw(&self) -> CtShader { self.0 }
}
impl Drop for Shader { fn drop(&mut self) { unsafe { ct_shader_destroy(self.0) } } }

pub struct Swapchain(CtSwapchain);
impl Swapchain {
    pub fn new(device: &Device, window: &Window) -> Result<Self, Error> {
        let mut h = ptr::null_mut();
        result(unsafe { ct_swapchain_create(device.raw(), window.raw(), &mut h) })?;
        Ok(Self(h))
    }
    pub fn begin(&self) -> Result<(), Error> { result(unsafe { ct_begin_frame(self.0) }) }
    pub fn pass(&self, r: f32, g: f32, b: f32, a: f32) -> Result<(), Error> {
        result(unsafe { ct_begin_render_pass(self.0, r, g, b, a) })
    }
    pub fn bind(&self, pipeline: &Pipeline) { unsafe { ct_bind_pipeline(self.0, pipeline.raw()) } }
    pub fn draw(&self, vertices: u32, instances: u32) { unsafe { ct_draw(self.0, vertices, instances) } }
    pub fn draw_vertices(&self, pipeline: &Pipeline, vertices: &[Vertex]) -> Result<(), Error> {
        result(unsafe { ct_draw_vertices(self.0, pipeline.raw(), vertices.as_ptr(), vertices.len() as u32) })
    }
    pub fn end_pass(&self) { unsafe { ct_end_render_pass(self.0) } }
    pub fn present(&self, vsync: bool) -> Result<(), Error> {
        result(unsafe { ct_end_frame(self.0, if vsync { 1 } else { 0 }) })
    }
    pub fn raw(&self) -> CtSwapchain { self.0 }
}
impl Drop for Swapchain { fn drop(&mut self) { unsafe { ct_swapchain_destroy(self.0) } } }

pub struct Pipeline(CtPipeline);
impl Pipeline {
    pub fn new(device: &Device, swapchain: &Swapchain, shader: &Shader) -> Result<Self, Error> {
        let mut h = ptr::null_mut();
        result(unsafe { ct_pipeline_create(device.raw(), swapchain.raw(), shader.raw(), &mut h) })?;
        Ok(Self(h))
    }
    pub fn raw(&self) -> CtPipeline { self.0 }
}
impl Drop for Pipeline { fn drop(&mut self) { unsafe { ct_pipeline_destroy(self.0) } } }
