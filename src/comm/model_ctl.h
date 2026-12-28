#ifndef IEC_MODEL_CTL_H
#define IEC_MODEL_CTL_H
/* 可控对象运行态。字段顺序与拆出前相同，布局和性能不变。 */

/* 一个可控数据对象。引用形如 domain/LN.DO。 */
typedef struct IecCtl {
  /* 对象与模型叶子 */
  IecNode *do_node;   /* 可控数据对象 */
  IecNode *ctl_model; /* CF 下的 ctlModel */
  IecNode *st_val;    /* 执行成功后要更新的状态 */
  char *ref;          /* 对象引用，形如 域名/逻辑节点.数据对象 */
  /* 选择 */
  uint32_t owner;     /* 当前选择者。0 表示没被选 */
  uint32_t deadline;  /* 选择超时的单调毫秒 */
  int state;          /* 0 空闲，1 已选择 */
  int sbo_ms;         /* 选择保持时间，缺省 30 秒 */
  int sbo_many;       /* sboClass=operate-many 时执行后仍保持选择 */
  /* 脉冲 */
  uint32_t pulse_until; /* 脉冲下一拍单调毫秒，0 表示没有进行中的脉冲 */
  uint32_t pulse_left;  /* 还要发出的脉冲次数 */
  uint32_t pulse_on;    /* pulseConfig.onDur，脉冲接通时长。 */
  uint32_t pulse_off;   /* pulseConfig.offDur，脉冲断开时长。 */
  int pulse_phase;      /* 1 正在 onDur，0 正在 offDur */
  int pulse_bool;       /* 脉冲期间的布尔 ctlVal */
  int pulse_dbpos;      /* 脉冲期间的双点 ctlVal */
  int pulse_bool_ok; /* 非 0：脉冲记下了布尔 ctlVal。 */
  int pulse_dbpos_ok; /* 非 0：脉冲记下了双点 ctlVal。 */
  /* 定时与增强安全等待 */
  int timed;          /* 非 0 表示等 operTm 到点再执行 */
  IecCtlCmd pending;  /* TimeActivatedOperate 记下的命令 */
  int oper_ms;        /* operTimeout，0 表示状态对上就结束 */
  int oper_wait;      /* 增强安全：等过程值跟上 ctlVal */
  uint32_t oper_until; /* operTimeout 到期的单调毫秒 */
  IecCtlCmd oper_cmd; /* 正在等过程值的那次 Operate */
  /* SBOw 记下的命令，超时或取消后清掉 */
  int sel_val_set;    /* 非 0：SBOw 已记下 ctlVal，Operate 必须一致 */
  int sel_bool;       /* SBOw 记下的布尔 ctlVal */
  int sel_dbpos; /* SBOw 记下的双点 ctlVal。 */
  int32_t sel_i32; /* SBOw 记下的整数 ctlVal。 */
  float sel_f; /* SBOw 记下的浮点 ctlVal。 */
  int sel_bool_ok;    /* SBOw 带了布尔 ctlVal */
  int sel_dbpos_ok; /* 非 0：SBOw 带了双点 ctlVal。 */
  int sel_int_ok; /* 非 0：SBOw 带了整数 ctlVal。 */
  int sel_float_ok; /* 非 0：SBOw 带了浮点 ctlVal。 */
  uint8_t sel_ctl_num; /* SBOw 记下的 ctlNum */
  int sel_test;        /* SBOw 记下的 Test */
  int sel_or_cat;      /* SBOw 记下的 origin.orCat */
  int sel_or_len;      /* SBOw 记下的 orIdent 长度 */
  uint8_t sel_or_ident[64]; /* SBOw 记下的 origin.orIdent。 */
} IecCtl;

#endif
