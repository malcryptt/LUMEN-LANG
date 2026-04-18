#pragma once

#include "../vm/vm.h"

namespace lumen {
namespace stdlib {

void register_struct_lib(VM &vm);
void register_inspect_lib(VM &vm);
void register_serialize_lib(VM &vm);
void register_signal_lib(VM &vm);
void register_timer_lib(VM &vm);
void register_buffer_lib(VM &vm);
void register_ipc_lib(VM &vm);
void register_copy_lib(VM &vm);
void register_sys_lib(VM &vm);
void register_traceback_lib(VM &vm);
void register_warnings_lib(VM &vm);
void register_atexit_lib(VM &vm);
void register_hash_lib(VM &vm);
void register_uuid_lib(VM &vm);
void register_plot_lib(VM &vm);
void register_table_lib(VM &vm);
void register_weakref_lib(VM &vm);
void register_math_lib(VM &vm);
void register_simd_lib(VM &vm);
void register_capability_lib(VM &vm);

void register_forensics_lib(VM &vm);
void register_steg_lib(VM &vm);
void register_sandbox_lib(VM &vm);
void register_audit_lib(VM &vm);
void register_smtp_lib(VM &vm);
void register_imap_lib(VM &vm);
void register_ssh_lib(VM &vm);
void register_icmp_lib(VM &vm);
void register_template_lib(VM &vm);

void register_pixel_auth(VM &vm);
void register_pixel_cron(VM &vm);
void register_pixel_excel(VM &vm);
void register_pixel_graphql(VM &vm);
void register_pixel_grpc(VM &vm);
void register_pixel_i18n(VM &vm);
void register_pixel_kafka(VM &vm);
void register_pixel_mail(VM &vm);
void register_pixel_metrics(VM &vm);
void register_pixel_pdf(VM &vm);
void register_pixel_redis(VM &vm);
void register_pixel_s3(VM &vm);
void register_pixel_ssh(VM &vm);
void register_io_lib(VM &vm);
void register_http_lib(VM &vm);
void register_ml_lib(VM &vm);

inline void register_all_stdlib(VM &vm) {
  register_struct_lib(vm);
  register_inspect_lib(vm);
  register_serialize_lib(vm);
  register_signal_lib(vm);
  register_timer_lib(vm);
  register_buffer_lib(vm);
  register_ipc_lib(vm);
  register_copy_lib(vm);
  register_sys_lib(vm);
  register_traceback_lib(vm);
  register_warnings_lib(vm);
  register_atexit_lib(vm);
  register_hash_lib(vm);
  register_uuid_lib(vm);
  register_plot_lib(vm);
  register_table_lib(vm);
  register_weakref_lib(vm);
  register_math_lib(vm);
  register_simd_lib(vm);
  register_capability_lib(vm);

  register_forensics_lib(vm);
  register_steg_lib(vm);
  register_sandbox_lib(vm);
  register_audit_lib(vm);
  register_smtp_lib(vm);
  register_imap_lib(vm);
  register_ssh_lib(vm);
  register_icmp_lib(vm);
  register_template_lib(vm);

  register_pixel_auth(vm);
  register_pixel_cron(vm);
  register_pixel_excel(vm);
  register_pixel_graphql(vm);
  register_pixel_grpc(vm);
  register_pixel_i18n(vm);
  register_pixel_kafka(vm);
  register_pixel_mail(vm);
  register_pixel_metrics(vm);
  register_pixel_pdf(vm);
  register_pixel_redis(vm);
  register_pixel_s3(vm);
  register_pixel_ssh(vm);
  register_io_lib(vm);
  register_http_lib(vm);
  register_ml_lib(vm);
}

} // namespace stdlib
} // namespace lumen
