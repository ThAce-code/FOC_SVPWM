/*
 * Sponsored License - for use in support of a program or activity
 * sponsored by MathWorks.  Not for government, commercial or other
 * non-sponsored organizational use.
 */

#ifndef foc_svpwm_h_
#define foc_svpwm_h_

#ifndef foc_svpwm_COMMON_INCLUDES_
#define foc_svpwm_COMMON_INCLUDES_
#include "rtwtypes.h"
#include "math.h"
#endif

#include "foc_svpwm_types.h"
#include <stddef.h>

/* 访问模型错误状态的兼容宏。 */
#ifndef rtmGetErrorStatus
#define rtmGetErrorStatus(rtm)         ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
#define rtmSetErrorStatus(rtm, val)    ((rtm)->errorStatus = (val))
#endif

/* 控制器状态：分别保存 d 轴和 q 轴 PI 的积分项。 */
typedef struct {
  real_T Integrator_DSTATE;            /* d轴积分状态 */
  real_T Integrator_DSTATE_o;          /* q轴积分状态 */
} DW_foc_svpwm_T;

/* 控制器输入。 */
typedef struct {
  real_T Ia;                           /* A相电流（也作为 alpha 轴电流） */
  real_T Ib;                           /* B相电流 */
  real_T Id_ref;                       /* d轴参考电流 */
  real_T Iq_ref;                       /* q轴参考电流 */
  real_T theta;                        /* 电角度，单位为弧度 */
} ExtU_foc_svpwm_T;

/* 控制器输出。 */
typedef struct {
  real_T Duty_a;                       /* A相占空比 */
  real_T Duty_b;                       /* B相占空比 */
  real_T Duty_c;                       /* C相占空比 */
} ExtY_foc_svpwm_T;

/* 模型结构体，仅保留一个错误状态字段用于兼容生成接口。 */
struct tag_RTM_foc_svpwm_T {
  const char_T * volatile errorStatus;
};

/* 全局状态、输入和输出实例。 */
extern DW_foc_svpwm_T foc_svpwm_DW;
extern ExtU_foc_svpwm_T foc_svpwm_U;
extern ExtY_foc_svpwm_T foc_svpwm_Y;

/* 控制器接口。 */
extern void foc_svpwm_initialize(void);
extern void foc_svpwm_step(void);
extern void foc_svpwm_terminate(void);

/* 模型句柄。 */
extern RT_MODEL_foc_svpwm_T *const foc_svpwm_M;

#endif
