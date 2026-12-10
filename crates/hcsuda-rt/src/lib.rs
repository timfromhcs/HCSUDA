//! hcsuda-rt — safe Rust bindings to the HCSUDA stable C ABI (HCS_API_VERSION 1).
//!
//! V19-004 scope: Init/Shutdown, device enumeration, memory budget, contexts,
//! buffers (upload/download/size/clear), flows, built-in kernels and dispatch.
//! Every binding mirrors `include/hcsuda/hcsuda*.h` exactly: struct_size fields,
//! handle ownership (Drop = destroy), Result<HcsError> mapping and the documented
//! capacity-query contract of hcsEnumerateDevices.
//!
//! `unsafe` is confined to the FFI boundary of this module. No Vulkan handle is
//! ever exposed.

use std::ffi::{c_char, c_void, CStr, CString};

/* Raw ABI declarations, mirroring hcsuda_errors.h -------------------------------- */

pub type HcsResult = i32;

pub const HCS_SUCCESS: i32 = 0;
pub const HCS_E_INVALID_ARGUMENT: i32 = 1;
pub const HCS_E_NOT_INITIALIZED: i32 = 2;
pub const HCS_E_ALREADY_INITIALIZED: i32 = 3;
pub const HCS_E_NO_DEVICE: i32 = 4;
pub const HCS_E_UNSUPPORTED_API_VERSION: i32 = 5;
pub const HCS_E_UNSUPPORTED_FEATURE: i32 = 6;
pub const HCS_E_OUT_OF_MEMORY: i32 = 7;
pub const HCS_E_DEVICE_LOST: i32 = 8;
pub const HCS_E_SHADER_COMPILE: i32 = 9;
pub const HCS_E_SPIRV_INVALID: i32 = 10;
pub const HCS_E_KERNEL_NOT_FOUND: i32 = 11;
pub const HCS_E_TIMEOUT: i32 = 12;
pub const HCS_E_IO: i32 = 13;
pub const HCS_E_MODEL_CORRUPT: i32 = 14;
pub const HCS_E_TRANSLATION_UNSUPPORTED: i32 = 15;
pub const HCS_E_SECURITY_POLICY: i32 = 16;
pub const HCS_E_INTERNAL: i32 = 17;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct HcsErrorInfo {
    pub struct_size: u32,
    pub code: i32,
    pub backend_result: i32,
    pub reserved: u32,
    pub message: [c_char; 256],
    pub operation: [c_char; 64],
    pub correlation_id: [c_char; 40],
}

impl Default for HcsErrorInfo {
    fn default() -> Self {
        HcsErrorInfo {
            struct_size: std::mem::size_of::<HcsErrorInfo>() as u32,
            code: 0,
            backend_result: 0,
            reserved: 0,
            message: [0; 256],
            operation: [0; 64],
            correlation_id: [0; 40],
        }
    }
}

/* Raw ABI declarations, mirroring hcsuda_types.h --------------------------------- */

pub const HCS_BACKEND_NONE: u32 = 0;
pub const HCS_BACKEND_CPU: u32 = 1;
pub const HCS_BACKEND_VULKAN: u32 = 2;

pub const HCS_BUFFER_USAGE_STORAGE: u32 = 1 << 0;
pub const HCS_BUFFER_USAGE_HOST_VISIBLE: u32 = 1 << 1;
pub const HCS_BUFFER_USAGE_TRANSFER_SRC: u32 = 1 << 2;
pub const HCS_BUFFER_USAGE_TRANSFER_DST: u32 = 1 << 3;

pub const HCS_DEVICE_FLAG_INTEGRATED: u32 = 1;
pub const HCS_MEMORY_FLAG_INTEGRATED: u32 = 1;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct HcsDeviceInfo {
    pub struct_size: u32,
    pub backend: u32,
    pub kind: u32,
    pub flags: u32,
    pub device_id: u64,
    pub vendor_id: u32,
    pub device_number: u32,
    pub api_version: u32,
    pub driver_version: u32,
    pub name: [c_char; 256],
    pub vendor: [c_char; 64],
    pub driver_info: [c_char; 256],
}

impl Default for HcsDeviceInfo {
    fn default() -> Self {
        HcsDeviceInfo {
            struct_size: std::mem::size_of::<HcsDeviceInfo>() as u32,
            backend: 0,
            kind: 0,
            flags: 0,
            device_id: 0,
            vendor_id: 0,
            device_number: 0,
            api_version: 0,
            driver_version: 0,
            name: [0; 256],
            vendor: [0; 64],
            driver_info: [0; 256],
        }
    }
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct HcsMemoryBudget {
    pub struct_size: u32,
    pub flags: u32,
    pub heap_bytes: u64,
    pub budget_bytes: u64,
    pub usage_bytes: u64,
    pub available_bytes: u64,
    pub reserve_bytes: u64,
}

impl Default for HcsMemoryBudget {
    fn default() -> Self {
        HcsMemoryBudget {
            struct_size: std::mem::size_of::<HcsMemoryBudget>() as u32,
            flags: 0,
            heap_bytes: 0,
            budget_bytes: 0,
            usage_bytes: 0,
            available_bytes: 0,
            reserve_bytes: 0,
        }
    }
}

#[repr(C)]
pub struct HcsInitDesc {
    pub struct_size: u32,
    pub flags: u32,
    pub app_name: *const c_char,
    pub app_version: u32,
    pub reserved: u32,
}

#[repr(C)]
pub struct HcsContextDesc {
    pub struct_size: u32,
    pub flags: u32,
    pub memory_cap_bytes: u64,
}

#[repr(C)]
pub struct HcsBufferDesc {
    pub struct_size: u32,
    pub usage: u32,
    pub size: u64,
    pub reserved: u64,
}

#[repr(C)]
pub struct HcsFlowDesc {
    pub struct_size: u32,
    pub flags: u32,
}

#[repr(C)]
pub struct HcsDispatchDesc {
    pub struct_size: u32,
    pub buffer_count: u32,
    pub group_count_x: u32,
    pub group_count_y: u32,
    pub group_count_z: u32,
    pub push_constants_size: u32,
    pub reserved: u32,
    pub reserved2: u64,
    pub buffers: [*mut c_void; 8],
    pub push_constants: [u8; 128],
}

impl Default for HcsDispatchDesc {
    fn default() -> Self {
        HcsDispatchDesc {
            struct_size: std::mem::size_of::<HcsDispatchDesc>() as u32,
            buffer_count: 0,
            group_count_x: 0,
            group_count_y: 0,
            group_count_z: 0,
            push_constants_size: 0,
            reserved: 0,
            reserved2: 0,
            buffers: [std::ptr::null_mut(); 8],
            push_constants: [0; 128],
        }
    }
}

/* Raw symbol bindings — loaded from hcsuda_shim.dll/.so (thin C forwarders).
 * The shim re-exports the stable C ABI; see src/core/shim/exports.c and the
 * CMake hcsuda_shim target. */

unsafe extern "C" {
    fn hcsShimInit(desc: *const HcsInitDesc) -> HcsResult;
    fn hcsShimShutdown() -> HcsResult;
    fn hcsShimEnumerateDevices(out: *mut HcsDeviceInfo, count: *mut u32) -> HcsResult;
    fn hcsShimGetDevice(index: u32, out_device: *mut *mut c_void) -> HcsResult;
    fn hcsShimGetMemoryBudget(device: *mut c_void, out: *mut HcsMemoryBudget) -> HcsResult;
    fn hcsShimCreateContext(
        device: *mut c_void,
        desc: *const HcsContextDesc,
        out: *mut *mut c_void,
    ) -> HcsResult;
    fn hcsShimDestroyContext(context: *mut c_void);
    fn hcsShimBufferCreate(
        context: *mut c_void,
        desc: *const HcsBufferDesc,
        out: *mut *mut c_void,
    ) -> HcsResult;
    fn hcsShimBufferUpload(
        buffer: *mut c_void,
        offset: u64,
        src: *const c_void,
        size: u64,
    ) -> HcsResult;
    fn hcsShimBufferDownload(
        buffer: *mut c_void,
        offset: u64,
        dst: *mut c_void,
        size: u64,
    ) -> HcsResult;
    fn hcsShimBufferSize(buffer: *mut c_void) -> u64;
    fn hcsShimBufferDestroy(buffer: *mut c_void);
    fn hcsShimFlowCreate(
        context: *mut c_void,
        desc: *const HcsFlowDesc,
        out: *mut *mut c_void,
    ) -> HcsResult;
    fn hcsShimFlowSynchronize(flow: *mut c_void, timeout_ns: u64) -> HcsResult;
    fn hcsShimFlowDestroy(flow: *mut c_void);
    fn hcsShimKernelCreate(
        context: *mut c_void,
        name: *const c_char,
        out: *mut *mut c_void,
    ) -> HcsResult;
    fn hcsShimKernelDestroy(kernel: *mut c_void);
    fn hcsShimDispatch(
        kernel: *mut c_void,
        desc: *const HcsDispatchDesc,
        flow: *mut c_void,
    ) -> HcsResult;
    fn hcsShimGetLastError(out_info: *mut HcsErrorInfo) -> HcsResult;
    fn hcsShimResultString(result: HcsResult) -> *const c_char;
    fn hcsShimGetVersionString() -> *const c_char;
    fn hcsShimGetApiVersion() -> u32;
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct HcsError {
    pub code: i32,
    pub message: String,
}

impl std::fmt::Display for HcsError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "{} ({})", self.message, self.code)
    }
}

impl std::error::Error for HcsError {}

pub type HcsResultOf<T> = Result<T, HcsError>;

fn last_error(code: i32) -> HcsError {
    unsafe {
        let mut info = HcsErrorInfo {
            struct_size: std::mem::size_of::<HcsErrorInfo>() as u32,
            ..Default::default()
        };
        if hcsShimGetLastError(std::ptr::addr_of_mut!(info)) == HCS_SUCCESS
            && !info.message.is_empty()
        {
            let msg = CStr::from_ptr(info.message.as_ptr())
                .to_string_lossy()
                .into_owned();
            return HcsError { code, message: msg };
        }
        let name_ptr = hcsShimResultString(code);
        let name = if name_ptr.is_null() {
            "unknown error".to_string()
        } else {
            CStr::from_ptr(name_ptr).to_string_lossy().into_owned()
        };
        HcsError {
            code,
            message: name,
        }
    }
}

fn check(code: i32) -> Result<(), HcsError> {
    if code == HCS_SUCCESS {
        Ok(())
    } else {
        Err(last_error(code))
    }
}

fn char_slice_to_string(slice: &[c_char]) -> String {
    let bytes: Vec<u8> = slice
        .iter()
        .take_while(|&&c| c != 0)
        .map(|&c| c as u8)
        .collect();
    String::from_utf8_lossy(&bytes).into_owned()
}

/* Safe API ------------------------------------------------------------------------ */

#[derive(Debug, Clone, PartialEq)]
pub struct DeviceInfo {
    pub backend: u32,
    pub kind: u32,
    pub flags: u32,
    pub device_id: u64,
    pub vendor_id: u32,
    pub api_version: u32,
    pub driver_version: u32,
    pub name: String,
    pub vendor: String,
    pub driver_info: String,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MemoryBudget {
    pub integrated: bool,
    pub heap_bytes: u64,
    pub budget_bytes: u64,
    pub usage_bytes: u64,
    pub available_bytes: u64,
    pub reserve_bytes: u64,
}

/// Runtime handle. Creating it calls hcsInit; dropping it calls hcsShutdown.
/// The C ABI documents a single global runtime, so this type is not Send/Sync.
pub struct Runtime {
    _private: (),
}

impl Runtime {
    /// Initializes the HCSUDA runtime with the given app identity.
    pub fn init(app_name: &str, app_version: u32) -> HcsResultOf<Runtime> {
        let c_name = CString::new(app_name).map_err(|_| HcsError {
            code: HCS_E_INVALID_ARGUMENT,
            message: "app_name contains NUL".into(),
        })?;
        let desc = HcsInitDesc {
            struct_size: std::mem::size_of::<HcsInitDesc>() as u32,
            flags: 0,
            app_name: c_name.as_ptr(),
            app_version,
            reserved: 0,
        };
        unsafe { check(hcsShimInit(&desc))? };
        Ok(Runtime { _private: () })
    }

    /// Enumerates all devices using the documented two-call capacity pattern.
    pub fn enumerate_devices(&self) -> HcsResultOf<Vec<DeviceInfo>> {
        let mut count: u32 = 0;
        unsafe {
            check(hcsShimEnumerateDevices(std::ptr::null_mut(), &mut count))?;
            if count == 0 {
                return Ok(Vec::new());
            }
            let mut raw = vec![HcsDeviceInfo::default(); count as usize];
            check(hcsShimEnumerateDevices(raw.as_mut_ptr(), &mut count))?;
            Ok(raw[..count as usize]
                .iter()
                .map(|d| DeviceInfo {
                    backend: d.backend,
                    kind: d.kind,
                    flags: d.flags,
                    device_id: d.device_id,
                    vendor_id: d.vendor_id,
                    api_version: d.api_version,
                    driver_version: d.driver_version,
                    name: char_slice_to_string(&d.name),
                    vendor: char_slice_to_string(&d.vendor),
                    driver_info: char_slice_to_string(&d.driver_info),
                })
                .collect())
        }
    }

    /// Opens a compute context on the device at `device_index`.
    pub fn create_context(&self, device_index: u32, memory_cap_bytes: u64) -> HcsResultOf<Context> {
        unsafe {
            let mut device: *mut c_void = std::ptr::null_mut();
            check(hcsShimGetDevice(device_index, &mut device))?;
            let desc = HcsContextDesc {
                struct_size: std::mem::size_of::<HcsContextDesc>() as u32,
                flags: 0,
                memory_cap_bytes,
            };
            let mut context: *mut c_void = std::ptr::null_mut();
            check(hcsShimCreateContext(device, &desc, &mut context))?;
            Ok(Context { raw: context })
        }
    }
}

impl Drop for Runtime {
    fn drop(&mut self) {
        unsafe {
            let _ = hcsShimShutdown();
        }
    }
}

/// A compute context bound to one device. Buffers/flows/kernels belong to it.
pub struct Context {
    pub(crate) raw: *mut c_void,
}

impl Context {
    /// Reads the documented memory budget for this context's device.
    pub fn memory_budget(&self, device_index: u32) -> HcsResultOf<MemoryBudget> {
        unsafe {
            let mut device: *mut c_void = std::ptr::null_mut();
            check(hcsShimGetDevice(device_index, &mut device))?;
            let mut budget = HcsMemoryBudget::default();
            check(hcsShimGetMemoryBudget(device, &mut budget))?;
            Ok(MemoryBudget {
                integrated: budget.flags & HCS_MEMORY_FLAG_INTEGRATED != 0,
                heap_bytes: budget.heap_bytes,
                budget_bytes: budget.budget_bytes,
                usage_bytes: budget.usage_bytes,
                available_bytes: budget.available_bytes,
                reserve_bytes: budget.reserve_bytes,
            })
        }
    }

    pub fn create_buffer(&self, usage: u32, size: u64) -> HcsResultOf<Buffer> {
        let desc = HcsBufferDesc {
            struct_size: std::mem::size_of::<HcsBufferDesc>() as u32,
            usage,
            size,
            reserved: 0,
        };
        unsafe {
            let mut buffer: *mut c_void = std::ptr::null_mut();
            check(hcsShimBufferCreate(self.raw, &desc, &mut buffer))?;
            Ok(Buffer { raw: buffer })
        }
    }

    pub fn create_flow(&self) -> HcsResultOf<Flow> {
        let desc = HcsFlowDesc {
            struct_size: std::mem::size_of::<HcsFlowDesc>() as u32,
            flags: 0,
        };
        unsafe {
            let mut flow: *mut c_void = std::ptr::null_mut();
            check(hcsShimFlowCreate(self.raw, &desc, &mut flow))?;
            Ok(Flow { raw: flow })
        }
    }

    pub fn create_kernel(&self, name: &str) -> HcsResultOf<Kernel> {
        let c_name = CString::new(name).map_err(|_| HcsError {
            code: HCS_E_INVALID_ARGUMENT,
            message: "kernel name contains NUL".into(),
        })?;
        unsafe {
            let mut kernel: *mut c_void = std::ptr::null_mut();
            check(hcsShimKernelCreate(self.raw, c_name.as_ptr(), &mut kernel))?;
            Ok(Kernel { raw: kernel })
        }
    }
}

impl Drop for Context {
    fn drop(&mut self) {
        unsafe { hcsShimDestroyContext(self.raw) };
    }
}

// SAFETY: The C ABI documents that runtime calls are externally synchronized;
// the Rust side keeps one Runtime per thread-scoped usage. Handles themselves
// are plain pointers to internally synchronized HCS objects.
unsafe impl Send for Context {}

pub struct Buffer {
    pub(crate) raw: *mut c_void,
}

impl Buffer {
    /// Element count for f32 storage (size()/4), or byte size for raw uses.
    pub fn byte_size(&self) -> u64 {
        unsafe { hcsShimBufferSize(self.raw) }
    }

    pub fn upload_f32(&self, data: &[f32]) -> HcsResultOf<()> {
        let bytes = data.len() * 4;
        let capacity = self.byte_size() as usize;
        if bytes > capacity {
            return Err(HcsError {
                code: HCS_E_INVALID_ARGUMENT,
                message: format!("upload of {bytes} bytes exceeds buffer capacity {capacity}"),
            });
        }
        unsafe {
            check(hcsShimBufferUpload(
                self.raw,
                0,
                data.as_ptr() as *const c_void,
                bytes as u64,
            ))
        }
    }

    pub fn download_f32(&self, out: &mut [f32]) -> HcsResultOf<()> {
        let bytes = out.len() * 4;
        let capacity = self.byte_size() as usize;
        if bytes > capacity {
            return Err(HcsError {
                code: HCS_E_INVALID_ARGUMENT,
                message: format!("download of {bytes} bytes exceeds buffer capacity {capacity}"),
            });
        }
        unsafe {
            check(hcsShimBufferDownload(
                self.raw,
                0,
                out.as_mut_ptr() as *mut c_void,
                bytes as u64,
            ))
        }
    }
}

impl Drop for Buffer {
    fn drop(&mut self) {
        unsafe { hcsShimBufferDestroy(self.raw) };
    }
}

unsafe impl Send for Buffer {}

pub struct Flow {
    pub(crate) raw: *mut c_void,
}

impl Flow {
    /// Waits for all submitted work; timeout_ns = u64::MAX waits indefinitely.
    pub fn synchronize(&self, timeout_ns: u64) -> HcsResultOf<()> {
        unsafe { check(hcsShimFlowSynchronize(self.raw, timeout_ns)) }
    }
}

impl Drop for Flow {
    fn drop(&mut self) {
        unsafe { hcsShimFlowDestroy(self.raw) };
    }
}

unsafe impl Send for Flow {}

pub struct Kernel {
    pub(crate) raw: *mut c_void,
}

impl Kernel {
    /// Dispatches over f32 buffers; `group_count` covers ceil(n / local_size).
    pub fn dispatch(
        &self,
        buffers: &[&Buffer],
        group_count: [u32; 3],
        flow: &Flow,
        push_constants: &[u8],
    ) -> HcsResultOf<()> {
        if buffers.len() > 8 {
            return Err(HcsError {
                code: HCS_E_INVALID_ARGUMENT,
                message: "at most 8 buffers can be bound".into(),
            });
        }
        if push_constants.len() > 128 {
            return Err(HcsError {
                code: HCS_E_INVALID_ARGUMENT,
                message: "push constants are limited to 128 bytes".into(),
            });
        }
        let mut desc = HcsDispatchDesc {
            group_count_x: group_count[0],
            group_count_y: group_count[1],
            group_count_z: group_count[2],
            buffer_count: buffers.len() as u32,
            push_constants_size: push_constants.len() as u32,
            ..Default::default()
        };
        desc.push_constants[..push_constants.len()].copy_from_slice(push_constants);
        for (slot, buffer) in desc.buffers.iter_mut().zip(buffers.iter()) {
            *slot = buffer.raw;
        }
        unsafe { check(hcsShimDispatch(self.raw, &desc, flow.raw)) }
    }
}

impl Drop for Kernel {
    fn drop(&mut self) {
        unsafe { hcsShimKernelDestroy(self.raw) };
    }
}

unsafe impl Send for Kernel {}

/// Returns the stable ABI version string via the documented getter (kept here
/// for smoke tests; symbol loaded lazily).
pub fn api_version_string() -> &'static str {
    static VERSION: std::sync::OnceLock<String> = std::sync::OnceLock::new();
    VERSION
        .get_or_init(|| unsafe {
            let ptr = hcsShimGetVersionString();
            if ptr.is_null() {
                return "<unavailable>".to_string();
            }
            std::ffi::CStr::from_ptr(ptr).to_string_lossy().into_owned()
        })
        .as_str()
}

pub fn api_version_number() -> u32 {
    unsafe { hcsShimGetApiVersion() }
}
