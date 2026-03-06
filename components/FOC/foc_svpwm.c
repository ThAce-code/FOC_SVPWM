/*
 * Sponsored License - for use in support of a program or activity
 * sponsored by MathWorks.  Not for government, commercial or other
 * non-sponsored organizational use.
 */

#include "foc_svpwm.h"
#include <math.h>
#include "rtwtypes.h"

/* 控制器内部状态：d轴与q轴电流环的积分项。 */
DW_foc_svpwm_T foc_svpwm_DW;

/* 控制器输入：两相采样电流、d/q轴参考电流、电角度。 */
ExtU_foc_svpwm_T foc_svpwm_U;

/* 控制器输出：三相 SVPWM 占空比。 */
ExtY_foc_svpwm_T foc_svpwm_Y;

/* 模型句柄仅为兼容生成接口而保留。 */
static RT_MODEL_foc_svpwm_T foc_svpwm_M_;
RT_MODEL_foc_svpwm_T *const foc_svpwm_M = &foc_svpwm_M_;

/*
 * 单步控制算法。
 *
 * 流程如下：
 * 1. 由电角度 theta 计算 sin/cos。
 * 2. 根据 Ia、Ib 做 Clarke + Park，得到 d/q 轴电流。
 * 3. 将 d/q 轴电流与参考值比较，经过 PI 得到 d/q 轴电压指令。
 * 4. 将 d/q 轴电压逆变换回静止坐标系 alpha/beta。
 * 5. 通过 SVPWM 的零序注入方法得到三相占空比。
 *
 * 这里积分项更新步长固定为 0.0001 s，也就是 100 us 控制周期。
 */
void foc_svpwm_step(void)
{
  real_T cos_theta;
  real_T i_beta;
  real_T id_error;
  real_T iq_error;
  real_T phase_a_ref;
  real_T phase_b_ref;
  real_T phase_c_ref;
  real_T sin_theta;
  real_T v_beta;
  real_T vd_cmd;
  real_T vq_cmd;
  real_T zero_sequence;

  /* 计算电角度的正弦和余弦，供 Park / 逆 Park 变换使用。 */
  sin_theta = sin(foc_svpwm_U.theta);
  cos_theta = cos(foc_svpwm_U.theta);

  /*
   * Clarke 变换的一部分：
   * alpha 轴直接使用 Ia，beta 轴由 Ia、Ib 重建。
   */
  i_beta = ((foc_svpwm_U.Ia + foc_svpwm_U.Ib) + foc_svpwm_U.Ib) *
    0.57735026918962584;

  /* d轴电流误差 = d轴参考电流 - 实际 d轴电流。 */
  id_error = foc_svpwm_U.Id_ref - (foc_svpwm_U.Ia * cos_theta +
    i_beta * sin_theta);

  /* d轴 PI 输出：比例项直接取误差，积分项保存在状态中。 */
  vd_cmd = id_error + foc_svpwm_DW.Integrator_DSTATE;

  /* q轴电流误差 = q轴参考电流 - 实际 q轴电流。 */
  iq_error = foc_svpwm_U.Iq_ref - (i_beta * cos_theta -
    foc_svpwm_U.Ia * sin_theta);

  /* q轴 PI 输出。 */
  vq_cmd = iq_error + foc_svpwm_DW.Integrator_DSTATE_o;

  /* 逆 Park：将 d/q 轴电压指令变回 alpha 轴电压。 */
  phase_a_ref = vd_cmd * cos_theta - vq_cmd * sin_theta;

  /* 为逆 Clarke / SVPWM 计算三相相电压中间量。 */
  phase_c_ref = 0.5 * phase_a_ref;
  v_beta = (vq_cmd * cos_theta + vd_cmd * sin_theta) * 0.8660254037844386;

  /* 由 alpha/beta 电压得到三相未注入零序的参考值。 */
  phase_b_ref = v_beta - phase_c_ref;
  phase_c_ref = (0.0 - phase_c_ref) - v_beta;

  /*
   * SVPWM 零序注入：
   * 取三相最大值与最小值的平均值作为公共偏置，
   * 让三相参考电压整体平移到可用母线范围内。
   */
  zero_sequence = (fmax(fmax(phase_a_ref, phase_b_ref), phase_c_ref)
                   + fmin(fmin(phase_a_ref, phase_b_ref), phase_c_ref)) * -0.5;

  /* 输出归一化后的三相占空比。 */
  foc_svpwm_Y.Duty_a = (phase_a_ref + zero_sequence) * 1.1547005383792517;
  foc_svpwm_Y.Duty_b = (phase_b_ref + zero_sequence) *
    1.1547005383792517;
  foc_svpwm_Y.Duty_c = (zero_sequence + phase_c_ref) * 1.1547005383792517;

  /* 更新 d/q 轴积分器，积分步长为 100 us。 */
  foc_svpwm_DW.Integrator_DSTATE += 0.0001 * id_error;
  foc_svpwm_DW.Integrator_DSTATE_o += 0.0001 * iq_error;
}

/* 初始化：当前算法没有额外初始化内容。 */
void foc_svpwm_initialize(void)
{
}

/* 结束：当前算法没有额外释放动作。 */
void foc_svpwm_terminate(void)
{
}
