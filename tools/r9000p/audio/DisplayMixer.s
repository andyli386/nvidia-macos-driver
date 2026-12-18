// NMXAudio 1737D9F3 only. The sole dev-mask call is in output initialization.
// For a device description containing "HDMI" at 17 in "NVIDIA (0x009f) (HDMI/DP 8ch)"
// choose NMXAudio's existing software gain path. No new gain code in the kernel.
// pcm->dev and the description offset are from nmx_pcm_name and device_get_desc.
// The device structure stores its name inline. Preserve the null mixer fallback.
.text
.globl _display_mixer_caps
_display_mixer_caps:
    movq (%rdi), %rcx
    xorl %eax, %eax
    jrcxz Ldone
    cmpl $0x494d4448, 0xbd(%rcx)
    je Ldone
    movq 0xa0(%rdi), %rcx
    jrcxz Ldone
    movl 0x18(%rcx), %eax
Ldone:
    retq
