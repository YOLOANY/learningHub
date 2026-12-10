# learningHub

个人学习总目录，集中维护学习计划、实践记录、查阅笔记和练习代码。2026-12-09 从现有文件快照建立根 Git 仓库，未合并各旧仓库的提交历史。

## 当前学习安排

- 当前使用《阶段学习计划》V3.1（2026-12-10）；实际项目确定前，按约 8 周的准备期安排推进，具体节奏按实际学习日顺延。
- 优先加强数据库、SQL 统计口径和 MyBatis，再结合真实代码练习 Spring Boot、测试、diff 审查以及 Docker / Linux 基础。
- 目标是做到“能看、能改、能判断”，不要求当前从零独立手写完整系统。
- Python 工程化、RAG 和 Agent 应用开发当前暂缓；基础阶段之后，再逐步走向独立搭建面向具体岗位的专精 Agent。

每周任务、验收标准和复盘要求以[阶段学习计划](./learningPlan/阶段学习计划.md)为准，不另建重复的逐日打卡表。

## 资料导航

| 资料 | 入口 | 用途 |
| --- | --- | --- |
| 学习计划 | [阶段学习计划.md](./learningPlan/阶段学习计划.md) | 当前准备期安排、数据库加强清单、框架 / 架构与 Docker 边界、读改判标准和安全规则 |
| 实践记录 | [学习能力与项目实践记录.md](./learningRecords/学习能力与项目实践记录.md) | 项目实践、验证证据、能力边界、课程基础和外部材料索引 |
| Java / Agent 手册 | [java-agent学习.md](./learningNotes/java-agent学习.md) | Java、Spring Boot、MySQL、MyBatis、Docker 与后续 Agent 路线的讲解和任务卡 |
| 软件工程笔记 | [软件工程基础.md](./learningNotes/软件工程基础.md) | 需求、设计、测试、发布、运维、安全和 AI 应用的工程基础 |
| 期末复习资料 | [期末复习资料](./learningNotes/期末复习资料/) | 电工电子技术B、线性代数、操作系统（双语）、数据结构与算法四份整理后的复习资料 |
| C++ 练习 | [cppLearn](./learningCode/cppLearn) | C++ 基础、面向对象和扫雷等练习 |
| Python 练习 | [pythonLearn](./learningCode/pythonLearn) | Python 分章节练习 |

## 记录原则

- 以**可运行、可测试、可解释**的成果作为验收依据，不以视频节数、学习时长或 AI 生成代码量评价掌握程度。
- 明确区分独立完成、提示后完成和尚未掌握，不夸大能力边界。
- 阶段性或按需更新关键结果，不记录琐碎问答流水账。
- 计划、能力证据和技术笔记分别维护，避免在多个文件中重复同一套进度。

## 外部资料

PlayEdu 二次开发、拾球记小程序、学校课程的原始课件和其他本地练习仍保留在各自目录，不放入本仓库；四门课程整理后的期末复习 Markdown 已纳入 `learningNotes/期末复习资料`。原始材料的具体位置见实践记录中的[主要材料索引](./learningRecords/学习能力与项目实践记录.md)。

## Git 与安全

- 根仓库为 `E:\learningHub`，当前分支 `main`，远端为 `https://github.com/YOLOANY/learningHub.git`；各子目录不再包含独立 `.git`。
- 忽略规则统一维护在根目录 `.gitignore`，子目录不再单独新增。
- 旧 GitHub 仓库及其远端未删除或修改。
- 提交前在 GitHub Desktop 中审查 diff，不提交 `.env`、密钥、个人配置或编译产物。
