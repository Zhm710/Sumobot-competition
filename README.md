---
title: "SumoBot 工程经验文档索引"
aliases:
  - SumoBot 工程经验
tags:
  - project/sumobot
  - engineering/index
status: reviewed
created: 2026-07-30
updated: 2026-08-16
note_type: index
---

# SumoBot 工程经验文档索引

原来的混合草稿已经按内容性质拆成两篇：

## 通用工程方法论

[EMBEDDED_ROBOT_DEBUGGING_METHODOLOGY_CN.md](docs/methodology/EMBEDDED_ROBOT_DEBUGGING_METHODOLOGY_CN.md)

回答：

- 怎样把模糊故障写成可重复问题；
- 怎样区分需求、感知、控制、电气和机械层；
- 怎样分段测量；
- 怎样做单变量和 A/B 判别；
- 怎样区分条件性补偿与根因修复；
- 怎样设计回归测试和保存证据。

不包含本车具体电压、PWM、引脚、端口和比赛行为。

## SumoBot 项目复盘

[SUMOBOT_PROJECT_RETROSPECTIVE_CN.md](docs/project/SUMOBOT_PROJECT_RETROSPECTIVE_CN.md)

回答：

- 这台 SumoBot 具体出现过哪些问题；
- 做过哪些代码、接线和结构决策；
- Motor Driver 测到了什么；
- 左右定向补偿如何形成；
- 当前固件行为是什么；
- 哪些问题已经解决、部分解决或仍未关闭；
- 超声波漏检和两车正面对抗两个研究问题如何验证。

## 详细工程账本

[ENGINEERING_RECORD_CN.md](docs/project/ENGINEERING_RECORD_CN.md)

保留更完整的版本状态、问题编号、测试矩阵、来源和下一步行动。

> [!note]
> 文档已于 2026-08-16 获得用户审阅确认并可提交 Git。比赛已经结束，后续只保留
> 开放研究讨论；文档目前尚未复制到 Obsidian Vault。
