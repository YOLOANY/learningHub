JAVA 17 · SPRING BOOT 3 · MYSQL · PYTHON · AGENT

# Java 后端与 Agent 学习手册

> 个人定制版：从 C++ / Python 迁移到真实项目

━━━━━━━━━━━━━━━━━━━━━━━━━━━━

不重讲变量、循环和面向对象常识  
当前以 MySQL 和数据库正确性为优先，结合 Spring Boot、分层架构、Docker 与真实代码练习“能看、能改、能判断”

- **当前起点**：有 C / C++、Python 和 C++ 面向对象基础；Java / Spring 在 PlayEdu 真实代码与测试中入门
- **当前主线**：MySQL 查询口径、表结构、事务和索引 + Spring Boot 请求链路、分层与模块边界 + MyBatis + 测试与 diff 审查
- **项目状态**：已进入实际项目组，但具体项目、技术栈、代码仓库和任务开始时间尚未确定；PlayEdu 暂作阅读与练习样本
- **长期方向**：基础阶段之后，独立搭建面向具体岗位的专精 Agent，包括业务数据与用户内容读取、知识检索、工具调用、权限、评测和部署
- **进度维护**：本手册负责讲解与查阅；学习安排以 E:\learningHub\learningPlan\阶段学习计划.md 为准，能力证据更新到 E:\learningHub\learningRecords\学习能力与项目实践记录.md

当前目标：不要求从零独立手写完整系统；能定位和读懂代码，在参考现有实现或 AI 辅助下完成局部修改，运行测试，并判断自己和 AI 生成的 SQL、代码与 diff 是否正确。

初版：2026 年 11 月 2 日；个人定制版：2026 年 12 月 4 日；2026 年 12 月 9 日按项目准备期调整定位；2026 年 12 月 10 日补充分层架构与改动影响分析

## 怎样使用这份手册

> 先看这里 不要从第 1 章第一页开始从头刷。你已经学过编程基础和一部分 Java / Spring，并在 PlayEdu 中接触过真实调用链、测试、事务与部署。先用第 0 章定位缺口，再按当前任务查阅对应章节。

- 学习安排只维护一处：当前周次和任务以 E:\learningHub\learningPlan\阶段学习计划.md 为准；本手册不另设一套逐日打卡计划。
- 已理解的不重复问：引用与 null、接口多态、集合泛型、基础 Stream、Bean / 依赖注入、YAML / 多环境、组件与 Mapper 扫描、断点调试，以及已记录的 SQL 练习不再从零重复。
- 没验过的不冒充掌握：能读懂、能在提示下修改、能独立判断是三种不同状态；课程看完、AI 生成完成和测试跑过也不能互相替代。
- 一次只解决一个任务：优先使用第 22 章任务卡、真实 Mapper 和本地合成数据，不同时新开 Java、前端、算法、中间件等多条主线。
- AI 用来提示、生成草稿和辅助审查：先自己预测结果、定位层次或说明业务口径，再让 AI 补充；AI 给出的 SQL、代码和 diff 必须由自己核对关键逻辑。

| 优先级 | 要解决的问题 | 查阅位置 | 使用时机 |
| --- | --- | --- | --- |
| P0 | 多表查询、聚合、NULL、日期、分页总数、事务、索引和 Mapper 怎样配合？ | 第 16 章 | 当前 MySQL / MyBatis 重点练习和真实查询审查 |
| P0 | Controller → Service → Mapper 怎样定位、校验、处理异常和测试？分层、模块边界和改动影响怎样判断？ | 第 17 章 | 阅读真实链路、分析窄模块架构、局部修改、Debug 与回归 |
| P1 | Git diff、Linux 日志、端口和 Docker 数据卷 / Compose 怎样安全操作？ | 第 18 章 | 提交审查、只读排错和部署前后检查 |
| 按需 | Java 语法、集合、异常和测试还有哪些缺口？ | 第 2～8、11 章 | 读代码或做局部修改遇到具体问题时查 |
| 后置 | Python 怎样从语法走向模块、测试和 FastAPI 服务？ | 第 19 章 | 正式进入 Agent 应用开发且确定使用 Python 后 |
| 后置 | 岗位 Agent 的模型调用、用户内容读取、RAG、工具和权限怎样做？ | 第 20 章 | 基础阶段之后，按实际项目或长期作品启动 |
| 按需 | 数据结构、操作系统与后端代码有什么联系？ | 第 21 章 | 遇到索引、集合、进程线程等问题时 |

## 0. 个人起点与学习地图

这份版本以截至 2026 年 12 月 9 日的学习记录和当前项目准备期安排为依据。它不是“零基础 Java 教程”，也不是要求一次学完的完整后端与 AI 路线图，而是一份围绕当前缺口和后续 Agent 方向的查阅手册。

### 0.1 当前能力快照

| 领域 | 已有基础或实践证据 | 下一步真正要补的 |
| --- | --- | --- |
| C / C++ / Python | 学过基本语法、容器、函数和 C++ 面向对象；Python 学过核心语法、函数、Lambda 与递归 | 通用概念按需迁移到 Java；Python 工程化留到 Agent 阶段，不同时铺开两套技术栈 |
| Java | 跟学至继承入门；在 PlayEdu 中核对过 null / 异常、接口多态、集合泛型、Stream 和配置注入 | 在真实代码中读懂局部逻辑、修改边界和异常处理，不重看零基础定义，不要求独立手写完整模块 |
| Spring Boot | 理解 Bean、@Service、依赖注入、@Value、多环境、组件 / Mapper 扫描和自动配置的基本区别；走过请求调用链 | 结合真实接口补参数校验、统一异常、DTO、业务规则和 @Transactional；同时读懂模块依赖、权限与事务边界，不脱离项目背源码或架构名词 |
| MySQL | 已学 DDL、DML、基础 DQL、函数和约束；完成 LEFT JOIN 对比、日期边界练习，并在提示下完成 COUNT / DISTINCT / COALESCE 统计 | 分页总数与稳定排序、统计口径审查、表结构与唯一约束、事务与幂等、索引与 EXPLAIN、安全数据变更 |
| PlayEdu | 走过真实调用链、Mapper XML、Debug、MySQL 集成测试、事务回滚、分页边界修改和 diff 审查；排行榜 SQL 练习有部分提示 | 继续作为读改判样本；提高结果预测、错误 SQL 判断、局部修改验证和 AI diff 审查能力，不继续扩展新功能 |
| Git / GitHub | 有 status / diff / log、分支合并、冲突处理和推送经历；协作流程问答已核对 | 提交前看 diff、排除无关文件和敏感信息；真实项目明确后按其流程练分支、PR 和审查 |
| Linux / Docker | 有 CentOS 7、FinalShell、远程部署、数据库核验和容器相关接触 | 系统理解镜像 / 容器、端口、数据卷、网络、Compose 和日志，能做只读检查与基础排错 |
| 数据结构 / 操作系统 | 数据结构学到图的邻接矩阵 / 表；操作系统学到内核级线程实现 | 联系集合、索引、进程线程和系统调用；不另开算法竞赛或内核开发主线 |
| Python / AI 应用 | 目前主要是 Python 基础；尚未系统学习大模型 API、RAG 和 Agent 开发 | 当前只用 AI 编程助手辅助学习；后续按岗位数据、用户内容读取、工具调用、权限、评测和部署逐步搭建 Agent |

> 能力边界 PlayEdu 的功能成果中有 AI 协作成分，你本人也实际参与了测试、部署、数据库核验、浏览器验收和代码理解。现有 SQL 练习中，完整查询仍可能依赖骨架或提示，因此不能扩大为“能独立设计完整 Java 模块、独立编写复杂统计 SQL 或负责生产数据库变更”。

### 0.2 当前准备期、真实项目与长期 Agent

| 阶段 | 当前顺序 | 阶段成果 |
| --- | --- | --- |
| 项目准备期 | MySQL / MyBatis 优先 → Spring Boot 请求、事务与分层架构 → 测试和 diff → Docker / Linux 基础 | 能读短调用链和窄模块边界，预测并核对 SQL 结果，说明小改动的影响范围，完成范围明确的局部修改，判断常见错误，运行相关测试 |
| 真实项目接入 | 按实际项目的语言、框架、仓库、数据和任务要求替换通用练习 | 在审查和既有规范下完成小任务：需求口径清楚、改动可解释、结果可验证、边界如实说明 |
| 长期 Agent 方向 | 模型 API 与结构化输出 → 受控工具调用 → 用户内容解析与检索 → 岗位数据和权限 → 评测迭代 → Docker 部署 | 能独立搭建一个面向具体岗位的专精 Agent，而不只是完成一次聊天演示 |
| 共同底座 | Git、SQL、HTTP / JSON、Linux / Docker、调试、测试、日志、文档、安全边界 | 能复现、验证、解释和审查自己或 AI 的改动，而不是只展示最终页面 |

这里的“独立搭建 Agent”指组装和审查模型应用、数据与工具链路，不要求从零训练模型。当前提到的“训练数据”主要是业务资料、示例数据和评测数据；若以后明确需要模型微调或强化学习，再单独评估。

### 0.3 哪些内容可以先跳过或后置

- 暂时跳过：第 12 章并发编程只保留“线程池和共享状态”概念，不需要现在深入 JUC、锁源码或性能调优。
- 按需查阅：PECS、自定义 HashMap 键、GC 算法、类加载、JVM 内存模型，不在当前项目准备期集中学习。
- 降低优先级：第 10 章 NIO 文件和控制台输入、第 13 章控制台综合项目，可用于补 Java 编码，但不能替代数据库、真实代码读改判和 Spring Boot 基础。
- 暂缓新路线：第 19 章 Python 工程化和第 20 章 Agent 技术细节先作为后续地图，当前不另开 FastAPI、向量数据库或 Agent 作品主线。
- 不要同时铺开：React / Vue 只按实际项目或 PlayEdu 任务选一个；Redis、Kafka、微服务、算法竞赛和内核开发都不是当前前置条件。
- 原有练习的定位：第 15 章 FizzBuzz、词频等只在某个语法点不熟时选做，不需要全部刷完；真实任务优先于空洞练习。

### 0.4 学习时始终问四个问题

- 这个值是什么类型？是基本类型、引用类型，还是可能为 null 的返回值？
- 这个请求经过哪些层？登录身份、参数校验、业务规则和 SQL 条件分别在哪里？
- 失败时会发生什么：编译错误、运行异常、事务回滚，还是测试通过但业务结果错误？
- 我留下了什么证据：代码、SQL、测试结果、调用链图、diff，还是能复现的问题报告？

## 1. 运行模型与开发环境

### 1.1 JDK、JRE、JVM：只需要先分清这三层

| 名称 | 作用 | 类比理解 |
| --- | --- | --- |
| JDK | 开发工具包：编译器 javac、运行工具、标准库等 | 写 Java 需要安装它 |
| JRE | 运行 Java 程序所需的运行环境 | 现代部署常由应用自行打包运行时 |
| JVM | 执行字节码的虚拟机，负责内存管理等 | 类似 Python 解释器的运行角色，但执行模型不同 |

Java 源代码先编译成与操作系统无关的字节码，再由对应平台的 JVM 执行。它与 C++ 通常直接生成机器码不同，也不等同于 Python 源码直接交给解释器的常见使用方式。

从源代码到运行

```java
Hello.java  ── javac ──>  Hello.class  ── java / JVM ──>  程序运行
 源代码                    字节码
```

### 1.2 安装与检查

- 安装一个 JDK 17 或更高版本。可选择 Eclipse Temurin、Microsoft Build of OpenJDK、Oracle JDK 等发行版。
- IDE 推荐使用 IntelliJ IDEA Community；也可以使用 VS Code 配合 Java 扩展。
- 安装后在终端执行下面两条命令。能显示版本号，再继续学习。

```text
java -version
javac -version
```

> 注意 IDE 里能运行但终端找不到 java，通常是 PATH 或项目 JDK 未配置。先在 IDE 的 Project SDK 中选择已安装的 JDK，再处理终端环境变量。

### 1.3 第一个程序

Hello.java

```java
public class Hello {
    public static void main(String[] args) {
        System.out.println("Hello, Java!");
    }
}
```

在文件所在目录编译并运行

```text
javac -encoding UTF-8 Hello.java
java Hello
```

| 写法 | 当前需要理解的含义 |
| --- | --- |
| public class Hello | 公开类 Hello；包含它的源文件必须叫 Hello.java |
| public static void main(String[] args) | 程序入口；static 表示无需创建 Hello 对象即可调用 |
| String[] args | 命令行参数数组 |
| System.out.println | 调用标准输出对象的 println 方法，并自动换行 |

> 先记住 运行 java Hello 时写的是主类名，不是 Hello.class，也不是 Hello.java。

### 1.4 注释、命名和代码风格

```java
// 单行注释
/* 多行注释 */
/** 文档注释：常用于公开类和方法。 */

class StudentService { }       // 类：UpperCamelCase
int totalScore = 0;            // 变量、方法：lowerCamelCase
static final int MAX_SIZE = 100; // 常量：UPPER_SNAKE_CASE
```

Java 代码通常使用 4 个空格缩进。缩进不改变语义，真正决定结构的是花括号；这与 Python 不同。

## 2. 基础语法速通：与 C++ / Python 对照

### 2.1 一张表先看懂差异

| 主题 | C++ | Python | Java |
| --- | --- | --- | --- |
| 类型检查 | 静态类型 | 动态类型 | 静态类型 |
| 常见入口 | int main(...) | 顶层代码 / main 约定 | public static void main(...) |
| 常量 | const / constexpr | 主要靠命名约定 | final |
| 动态数组 | std::vector | list | ArrayList |
| 哈希表 | std::unordered_map | dict | HashMap |
| 空引用 | nullptr | None | null |
| 对象释放 | 析构 / RAII | 引用计数等实现机制 | GC 管理内存；资源仍需主动关闭 |
| 多继承 | 支持类的多继承 | 支持 | 类单继承；可实现多个接口 |

### 2.2 基本类型、引用类型与变量

Java 是静态类型语言。局部变量必须先初始化再使用；基本类型保存值本身，引用类型变量保存指向对象的引用。不要把 Java 引用理解成 C++ 引用，它更接近“不能自己做指针运算的对象句柄”。

| 类别 | 类型 | 说明 |
| --- | --- | --- |
| 整数 | byte、short、int、long | 默认整数字面量是 int；long 字面量加 L |
| 浮点 | float、double | 默认浮点字面量是 double；float 加 f |
| 字符 | char | 16 位 UTF-16 代码单元；单引号 |
| 布尔 | boolean | 只有 true / false，不能与 0 / 1 混用 |
| 引用 | String、数组、类、接口等 | 可为 null；默认字段初始化为 null |

```java
public class Basics {
    public static void main(String[] args) {
        int count = 10;
        long population = 3_000_000_000L;
        double price = 19.9;
        boolean ready = true;
        char grade = 'A';
        String name = "Java";

        final int MAX_RETRY = 3; // 初始化后不能再次赋值
        var message = "类型由编译器推断为 String"; // 仅用于局部变量
        // var 不是动态类型，之后不能让 message 指向 int。

        System.out.println(count + " " + name + " " + message);
    }
}
```

> 类型提醒 byte、short、char 参与算术运算时通常提升为 int；复合赋值如 b += 1 会带隐式窄化转换，但 b = b + 1 对 byte 往往无法直接编译。

### 2.3 运算与类型转换

```text
int a = 7;
int b = 2;
System.out.println(a / b);          // 3：整数除法
System.out.println(a % b);          // 1
System.out.println((double) a / b); // 3.5

long big = 3_000_000_000L;
int narrowed = (int) big; // 显式窄化；超出范围可能丢失信息

int parsed = Integer.parseInt("42");
String text = String.valueOf(123);
```

- 除法：两个 int 相除仍得 int，不会自动变成 Python 的浮点结果。
- 自增：++i 与 i++ 的表达式值不同；单独写成一行时效果相同。
- 逻辑：&&、|| 有短路；&、| 对 boolean 不短路，对整数执行位运算。
- 溢出：int 溢出默认不会抛异常；需要检查时可用 Math.addExact、Math.multiplyExact。

### 2.4 相等性：==、equals 与 Python 的 is

| 需求 | Java 写法 | 说明 |
| --- | --- | --- |
| 比较基本类型值 | a == b | int、double、boolean 等 |
| 比较对象内容 | a.equals(b) | 前提是 a 非 null 且类正确实现 equals |
| 比较是否同一对象 | a == b | 对引用类型比较引用，而非内容 |
| 可能为 null 的对象比较 | Objects.equals(a, b) | 更安全的通用写法 |

```text
String a = new String("java");
String b = new String("java");
System.out.println(a == b);      // false：不是同一对象
System.out.println(a.equals(b)); // true：内容相同

Integer x = 128;
Integer y = 128;
System.out.println(x.equals(y)); // true：包装类型也用 equals
```

> 高频错误 不要用 == 比较 String 内容，也不要因为某些小 Integer 用 == 看似可用，就把 == 当成通用值比较。

## 3. 控制流、数组与方法

### 3.1 条件与循环

```text
int score = 86;
if (score >= 90) {
    System.out.println("优秀");
} else if (score >= 60) {
    System.out.println("通过");
} else {
    System.out.println("未通过");
}

for (int i = 0; i < 5; i++) {
    if (i == 2) continue;
    if (i == 4) break;
    System.out.println(i);
}

String[] names = {"Lin", "Wang", "Chen"};
for (String name : names) { // 类似 C++ 范围 for / Python for name in names
    System.out.println(name);
}
```

if 和 while 的条件必须是 boolean。Java 不允许 if (1) 这种 C++ 写法，也不会像 Python 那样按“真值性”自动解释字符串或集合。

### 3.2 现代 switch：箭头形式优先

```java
enum Level { LOW, MEDIUM, HIGH }

class SwitchDemo {
    public static void main(String[] args) {
        Level level = Level.HIGH;
        String message = switch (level) {
            case LOW -> "低";
            case MEDIUM, HIGH -> "需要关注";
        };
        System.out.println(message);
    }
}
```

Java 17 的 switch 可作为表达式返回值。箭头分支默认不会贯穿；传统 case ...: 若缺少 break 会继续执行下一分支。

### 3.3 数组：固定长度，不是 Python list

```java
import java.util.Arrays;

public class ArrayDemo {
    public static void main(String[] args) {
        int[] nums = {3, 1, 4, 1, 5};
        System.out.println(nums.length); // 长度是字段，不加 ()

        Arrays.sort(nums); // 原地排序
        System.out.println(Arrays.toString(nums));
        System.out.println(nums); // 不是内容，而是类似 [I@... 的对象描述

        int[] copy = Arrays.copyOf(nums, nums.length);
        int[][] matrix = {{1, 2}, {3, 4}};
        System.out.println(matrix[1][0]); // 3
    }
}
```

数组创建后长度不可变。需要动态增删时使用 ArrayList。基本类型数组元素默认初始化为 0，boolean 为 false，引用类型为 null。

### 3.4 方法、重载与可变参数

```java
public class Methods {
    static int add(int a, int b) {
        return a + b;
    }

    static double add(double a, double b) { // 重载：参数列表不同
        return a + b;
    }

    static int sum(int... values) { // 可变参数，本质上是 int[]
        int total = 0;
        for (int value : values) total += value;
        return total;
    }

    public static void main(String[] args) {
        System.out.println(add(2, 3));
        System.out.println(sum(1, 2, 3, 4));
    }
}
```

- Java 支持方法重载，不支持 Python 式默认参数；可用重载或 Builder 等方式表达可选配置。
- 不能只靠返回类型区分重载；方法名和参数列表共同构成方法签名。
- main 中直接调用同类方法时，方法通常也要是 static；理解对象后再决定何时移除 static。

### 3.5 参数传递：Java 始终是按值传递

基本类型传入的是值副本；对象类型传入的是引用值副本。因此方法可以修改传入对象的内容，但不能让调用者的变量改为指向另一个对象。Java 没有 C++ 的 T& 或 T* 参数语义。

```text
static void reset(StringBuilder builder) {
    builder.setLength(0); // 会影响调用者看到的同一对象
}

static void replace(StringBuilder builder) {
    builder = new StringBuilder("new"); // 只修改局部引用副本
}
```

## 4. String、包装类型与精确数值

### 4.1 String 不可变

String 对象创建后内容不能改变。拼接、replace、trim 等操作会返回新字符串，不会修改原对象。不可变性让字符串适合共享和作为 HashMap 键。

```text
String raw = "  Java 17  ";
String cleaned = raw.trim();
System.out.println(cleaned.toUpperCase()); // JAVA 17
System.out.println(cleaned.startsWith("Java")); // true
System.out.println(cleaned.substring(0, 4)); // Java；含头不含尾
System.out.println("ab".repeat(3)); // ababab

String label = String.format("name=%s, score=%.1f", "Lin", 95.5);
String same = "name=%s, score=%.1f".formatted("Lin", 95.5);
System.out.println(label);
```

### 4.2 大量拼接使用 StringBuilder

```text
StringBuilder builder = new StringBuilder();
for (int i = 0; i < 5; i++) {
    builder.append(i).append(i < 4 ? "," : "");
}
String result = builder.toString(); // 0,1,2,3,4
```

StringBuilder 可变、非线程安全，单线程拼接优先使用。StringBuffer 是较早的同步版本，不应作为默认选择。少量 + 拼接很清晰，不必机械替换。

### 4.3 文本块与空字符串判断

```text
String json = """
        {
          "name": "Lin",
          "score": 95
        }
        """;

String input = "  ";
System.out.println(input.isEmpty()); // false：长度不是 0
System.out.println(input.isBlank()); // true：只有空白字符
```

### 4.4 包装类型与自动装箱

| 基本类型 | 包装类型 | 常用转换 |
| --- | --- | --- |
| int | Integer | Integer.parseInt、Integer.valueOf |
| long | Long | Long.parseLong |
| double | Double | Double.parseDouble |
| boolean | Boolean | Boolean.parseBoolean |
| char | Character | Character.isDigit、isLetter |

泛型不能使用基本类型，所以应写 List<Integer> 而不是 List<int>。自动装箱会在 int 与 Integer 之间转换，但包装类型可为 null，拆箱时若遇 null 会抛 NullPointerException。

### 4.5 金额使用 BigDecimal，不用 double

```text
import java.math.BigDecimal;

BigDecimal price = new BigDecimal("0.10");
BigDecimal total = price.add(new BigDecimal("0.20"));
System.out.println(total); // 0.30

// 避免 new BigDecimal(0.1)：二进制浮点误差可能已被带入。
```

> 比较 BigDecimal compareTo 只比较数值；equals 还比较 scale。例如 new BigDecimal("1.0") 与 new BigDecimal("1.00") 的 compareTo 为 0，但 equals 为 false。

## 5. 面向对象：类、封装与对象生命周期

### 5.1 一个完整的类

BankAccount.java

```java
public class BankAccount {
    private final String id;
    private long balanceInCents; // 用“分”保存金额，避免浮点误差

    public BankAccount(String id) {
        if (id == null || id.isBlank()) {
            throw new IllegalArgumentException("id 不能为空");
        }
        this.id = id;
        this.balanceInCents = 0;
    }

    public void deposit(long amountInCents) {
        if (amountInCents <= 0) {
            throw new IllegalArgumentException("存款金额必须为正数");
        }
        balanceInCents = Math.addExact(balanceInCents, amountInCents);
    }

    public long getBalanceInCents() {
        return balanceInCents;
    }

    public String getId() {
        return id;
    }
}
```

```java
BankAccount account = new BankAccount("A001");
account.deposit(12_50);
System.out.println(account.getBalanceInCents()); // 1250
// account.balanceInCents = -1; // 编译错误：private 不可从外部直接访问
```

| 组成 | 作用 | 与已有经验的连接 |
| --- | --- | --- |
| 字段 | 保存对象状态 | 类似 C++ 成员变量 / Python 实例属性 |
| 构造器 | 建立合法对象，名称与类名相同 | 类似 C++ 构造函数 / Python __init__ |
| 方法 | 定义对象行为 | 首参数不需要像 Python 那样显式写 self |
| this | 当前对象引用；也用于区分同名字段和参数 | 类似 C++ this 指向的对象 / Python self |
| private | 隐藏实现，保护不变量 | 不要默认把所有字段做成 public |

### 5.2 访问控制与包

| 修饰符 | 同类 | 同包 | 子类 | 所有位置 |
| --- | --- | --- | --- | --- |
| private | 是 | 否 | 否 | 否 |
| 不写（包私有） | 是 | 是 | 仅同包 | 否 |
| protected | 是 | 是 | 是，但跨包访问有规则 | 否 |
| public | 是 | 是 | 是 | 是 |

包用于组织代码并避免命名冲突，包名通常使用全小写域名反写形式，如 com.example.shop。包对应源码目录；import 只是让你少写完整类名，不负责下载依赖。

src/main/java/com/example/shop/Demo.java 的包声明

```java
package com.example.shop;

import java.util.ArrayList;
import java.util.List;

public class Demo {
    private final List<String> items = new ArrayList<>();
}
```

### 5.3 static：属于类，而不是某个对象

```java
public class Counter {
    private static int created = 0;
    private final int id;

    public Counter() {
        created++;
        id = created;
    }

    public static int getCreated() {
        return created;
    }

    public int getId() {
        return id;
    }
}
```

- 静态成员通过类名访问，如 Counter.getCreated()。
- 静态方法没有 this，不能直接访问实例字段。
- 不要把所有方法都写成 static；那往往只是用 Java 语法写过程式代码。
- 可变的 static 字段会形成全局共享状态，增加测试和并发难度。

### 5.4 record：不可变数据载体的简写

```java
public record Point(int x, int y) { }

Point point = new Point(3, 4);
System.out.println(point.x());       // 访问器是 x()，不是 getX()
System.out.println(point);           // 自动提供有意义的 toString()
System.out.println(point.equals(new Point(3, 4))); // true
```

record 自动生成构造器、访问器、equals、hashCode 和 toString，字段默认是 private final。它适合值对象，但不是“任何类的简化版”；需要可变状态或复杂继承时仍使用普通类。

### 5.5 对象创建与垃圾回收

new 创建对象；不再可达的对象由 GC 在合适时间回收。Java 没有确定性析构函数，也不应依赖 finalize 做清理。文件、Socket、数据库连接等非内存资源必须明确关闭，优先用 try-with-resources。

> 从 C++ 迁移 不要试图用 new/delete 的思维管理 Java 内存；但 RAII 的“资源获取后必须可靠释放”思想仍然重要，只是常用 try-with-resources 表达。

## 6. 继承、接口、多态与枚举

### 6.1 继承与重写

```java
abstract class Shape {
    public abstract double area();

    public String description() {
        return String.format("%s, area=%.2f", getClass().getSimpleName(), area());
    }
}

final class Circle extends Shape {
    private final double radius;

    Circle(double radius) {
        if (radius <= 0) throw new IllegalArgumentException("半径必须为正数");
        this.radius = radius;
    }

    @Override
    public double area() {
        return Math.PI * radius * radius;
    }
}

final class Rectangle extends Shape {
    private final double width;
    private final double height;

    Rectangle(double width, double height) {
        this.width = width;
        this.height = height;
    }

    @Override
    public double area() {
        return width * height;
    }
}
```

```java
import java.util.List;

List<Shape> shapes = List.of(new Circle(2), new Rectangle(3, 4));
for (Shape shape : shapes) {
    System.out.println(shape.description()); // 运行时动态分派到具体 area()
}
```

- abstract：抽象类不能被实例化；抽象方法由具体子类实现。
- @Override：让编译器检查是否真的重写了父类方法，建议始终写。
- super：可调用父类构造器或被重写的方法；构造器第一句可为 super(...)。
- final：修饰类表示不可继承，修饰方法表示不可重写，修饰变量表示不可再次赋值。

### 6.2 接口：描述能力，面向抽象编程

```java
interface Printable {
    String toText();

    default void print() { // 提供默认实现，实现类可重写
        System.out.println(toText());
    }
}

class Label implements Printable {
    private final String value;

    Label(String value) {
        this.value = value;
    }

    @Override
    public String toText() {
        return "[ " + value + " ]";
    }
}
```

| 选择 | 适合场景 |
| --- | --- |
| 接口 | 多个不相关类共同具备一种能力；需要多重实现；定义服务边界 |
| 抽象类 | 一组相关子类共享状态、构造器或非 public 实现 |
| 具体父类 | 确有稳定的“是一个”关系，并需要继承已有实现 |

> 设计原则 优先组合，谨慎继承。不要因为两个类恰好有同名字段，就强行建立父子关系。

### 6.3 多态、转型与 instanceof

```text
Shape shape = new Circle(2);
System.out.println(shape.area());

if (shape instanceof Circle circle) { // Java 16+ 模式匹配
    System.out.println("圆形面积：" + circle.area());
}
```

向下转型前应确认设计是否必要。频繁使用 instanceof 或强制转型，可能意味着更应该把行为放进共同抽象中，让多态完成分派。

### 6.4 枚举：有限且固定的取值

```text
enum OrderStatus {
    CREATED, PAID, SHIPPED, CANCELLED
}

OrderStatus status = OrderStatus.PAID;
System.out.println(status.name()); // PAID
System.out.println(status == OrderStatus.PAID); // 枚举实例可用 == 比较
```

枚举比零散 int 常量更安全，也可以拥有字段和方法。表示可扩展的外部状态、数据库码值时，还需考虑新增值与兼容性。

## 7. 集合与泛型

### 7.1 先掌握三种集合

| 需求 | 接口 | 常用实现 | 典型特点 |
| --- | --- | --- | --- |
| 有序、按索引访问、允许重复 | List | ArrayList | 动态数组；末尾增删通常高效 |
| 去重、成员判断 | Set | HashSet | 不保证遍历顺序；依赖 equals/hashCode |
| 键值映射 | Map | HashMap | 键唯一；get、put、remove |
| 保持插入顺序的映射 | Map | LinkedHashMap | 按插入顺序遍历 |
| 排序映射 | NavigableMap | TreeMap | 键有序；操作通常 O(log n) |

声明变量时通常面向接口，如 List<String> names = new ArrayList<>()；需要调用某个实现特有的方法时再使用具体类型。

### 7.2 List、Set、Map 常用写法

```java
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

List<String> names = new ArrayList<>();
names.add("Lin");
names.add("Wang");
names.add(1, "Chen");
System.out.println(names.get(0));
names.remove("Wang");
names.removeIf(name -> name.startsWith("C"));

Set<String> unique = new HashSet<>(names);
System.out.println(unique.contains("Lin"));

Map<String, Integer> scores = new HashMap<>();
scores.put("Lin", 95);
scores.put("Wang", 88);
System.out.println(scores.getOrDefault("Chen", 0));

for (Map.Entry<String, Integer> entry : scores.entrySet()) {
    System.out.println(entry.getKey() + "=" + entry.getValue());
}
```

### 7.3 不可变集合与可变集合

```java
List<String> fixed = List.of("A", "B");
// fixed.add("C"); // 运行时报 UnsupportedOperationException

List<String> mutable = new ArrayList<>(fixed);
mutable.add("C"); // 正确：复制到可变 ArrayList

Map<String, Integer> constants = Map.of("A", 1, "B", 2);
```

> 注意 Arrays.asList(array) 返回的列表支持 set，但不支持 add/remove；List.of、Map.of 返回的集合不支持结构性修改。不要把“大小固定”和“完全不可变”混为一谈。

### 7.4 词频统计：Python dict 思路的 Java 版本

```java
import java.util.HashMap;
import java.util.Map;
import java.util.TreeMap;

String text = "java python java cpp java python";
Map<String, Integer> counts = new HashMap<>();
for (String word : text.split(" ")) {
    counts.merge(word, 1, Integer::sum);
}
System.out.println(counts);

// TreeMap 按键排序；不会修改原 HashMap。
System.out.println(new TreeMap<>(counts));
```

### 7.5 泛型：把类型错误留在编译期

```java
import java.util.List;

static <T> T first(List<T> items) {
    if (items.isEmpty()) {
        throw new IllegalArgumentException("列表不能为空");
    }
    return items.get(0);
}

String value = first(List.of("A", "B")); // 编译器推断 T 为 String
```

| C++ 模板 | Java 泛型需要知道的差异 |
| --- | --- |
| 编译期实例化模板代码 | 主要做编译期类型检查；运行时存在类型擦除 |
| 可用基本类型做模板参数 | 泛型参数必须是引用类型，如 Integer |
| 模板元编程能力强 | Java 泛型目标更聚焦类型安全，不是模板元编程 |
| 可创建 T 对象的常见写法 | 不能直接 new T()；通常传 Supplier<T> 或工厂 |

### 7.6 通配符与 PECS

```java
static double sum(List<? extends Number> numbers) {
    double result = 0;
    for (Number number : numbers) result += number.doubleValue();
    return result;
}

List<Integer> integers = List.of(1, 2, 3);
System.out.println(sum(integers));
```

? extends T 适合从集合读取 T，? super T 适合向集合写入 T。记忆口诀 PECS：Producer Extends，Consumer Super。只是同时读写或不需要放宽参数类型时，不必强行使用通配符。

### 7.7 自定义对象作为 HashMap 键

对象放入 HashSet 或作为 HashMap 键时，必须一致地实现 equals 和 hashCode：相等对象必须有相同哈希码，且对象作为键期间不要修改参与相等判断的字段。record 会自动基于组件生成二者。

```java
record UserId(long value) { }

Map<UserId, String> users = new HashMap<>();
users.put(new UserId(1001), "Lin");
System.out.println(users.get(new UserId(1001))); // Lin
```

## 8. 异常与资源管理

### 8.1 异常不是普通流程控制

| 类别 | 例子 | 处理方式 |
| --- | --- | --- |
| 受检异常 | IOException、SQLException | 编译器要求捕获或声明 throws |
| 非受检异常 | IllegalArgumentException、NullPointerException | 通常表示编程错误或运行时失败 |
| Error | OutOfMemoryError | 通常不是应用应捕获并继续的普通异常 |

throw 用于抛出异常；throws 写在方法声明上，表示可能把某些受检异常交给调用者处理。二者不要混淆。

### 8.2 解析输入：保留原因，给调用者清晰错误

```text
static int parsePositiveInt(String text) {
    try {
        int value = Integer.parseInt(text);
        if (value <= 0) {
            throw new IllegalArgumentException("必须为正整数：" + text);
        }
        return value;
    } catch (NumberFormatException e) {
        throw new IllegalArgumentException("不是合法整数：" + text, e);
    }
}
```

```text
try {
    int value = parsePositiveInt("42");
    System.out.println(value);
} catch (IllegalArgumentException e) {
    System.err.println("输入错误：" + e.getMessage());
} finally {
    // 通常用于清理；有资源时优先 try-with-resources。
}
```

### 8.3 try-with-resources：自动关闭资源

```text
import java.io.BufferedWriter;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

static void writeReport(Path path) throws IOException {
    try (BufferedWriter writer = Files.newBufferedWriter(path, StandardCharsets.UTF_8)) {
        writer.write("第一行");
        writer.newLine();
        writer.write("第二行");
    } // 正常返回或抛异常都会关闭 writer
}
```

实现 AutoCloseable 的资源可以放进 try(...) 中。不要依赖 GC 关闭文件或连接。若同时发生主体异常和关闭异常，关闭异常会作为 suppressed exception 保留。

### 8.4 自定义异常与处理原则

```java
public class DuplicateStudentException extends RuntimeException {
    public DuplicateStudentException(String id) {
        super("学生已存在：" + id);
    }
}
```

- 在最接近问题且能提供上下文的位置补充信息，在真正知道如何处理的位置捕获。
- 不要写空 catch；不要无差别 catch (Exception e) 后假装成功。
- 底层异常作为 cause 保留，避免丢失根因；日志不要到处重复打印同一异常。
- 校验参数常用 IllegalArgumentException；对象状态不允许操作可用 IllegalStateException。

## 9. Lambda、方法引用、Stream 与 Optional

### 9.1 Lambda：把行为作为值传递

```java
import java.util.ArrayList;
import java.util.Comparator;
import java.util.List;

record Student(String name, int score) { }

List<Student> students = new ArrayList<>(List.of(
        new Student("Lin", 92),
        new Student("Wang", 85),
        new Student("Chen", 92)
));

students.sort(Comparator.comparingInt(Student::score)
        .reversed()
        .thenComparing(Student::name));
students.forEach(student -> System.out.println(student.name()));
```

Lambda 可理解为函数式接口实例的简写。函数式接口只有一个抽象方法，例如 Runnable、Callable<T>、Comparator<T>、Function<T,R>。方法引用 Student::score 等价于 student -> student.score()。

### 9.2 Stream：声明“怎样变换数据”

```java
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

record Product(String name, String category, double price) { }

List<Product> products = List.of(
        new Product("Pen", "stationery", 3.5),
        new Product("Book", "stationery", 25.0),
        new Product("Tea", "food", 18.0)
);

List<String> result = products.stream()
        .filter(product -> product.price() >= 10)
        .sorted(Comparator.comparingDouble(Product::price).reversed())
        .map(Product::name)
        .toList(); // Java 16+，返回不可修改列表
System.out.println(result); // [Book, Tea]

Map<String, Double> averageByCategory = products.stream()
        .collect(Collectors.groupingBy(
                Product::category,
                Collectors.averagingDouble(Product::price)
        ));
System.out.println(averageByCategory);
```

| Python 思路 | Java Stream |
| --- | --- |
| filter + map + 推导式 | stream().filter(...).map(...).toList() |
| sum / min / max | mapToDouble(...).sum() / min() / max() |
| 分组统计 | collect(Collectors.groupingBy(...)) |
| sorted(key=...) | sorted(Comparator.comparing(...)) |

> 使用边界 Stream 适合清晰的数据流水线，不是所有 for 循环的替代品。复杂分支、需要提前 break、需要修改外部状态时，普通循环往往更直观。Stream 只能消费一次。

### 9.3 Optional：表达“可能没有返回值”

```java
static Optional<Student> findTopStudent(List<Student> students) {
    return students.stream().max(Comparator.comparingInt(Student::score));
}

String message = findTopStudent(students)
        .map(student -> "最高分：" + student.name())
        .orElse("没有学生");
System.out.println(message);
```

- Optional 适合作为查询方法的返回类型，让调用者显式处理空结果。
- 优先 orElse、orElseGet、orElseThrow、ifPresent、map；不要在未检查时直接 get()。
- orElse 的参数总会求值；昂贵或有副作用的默认值计算使用 orElseGet(() -> ...)。
- 通常不要把 Optional 用作字段、方法参数或集合元素。

## 10. 实用标准库：文件、时间与输入

### 10.1 NIO 文件读写：明确指定 UTF-8

```java
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

public class FileDemo {
    public static void main(String[] args) throws Exception {
        Path directory = Path.of("data");
        Files.createDirectories(directory);
        Path file = directory.resolve("notes.txt");

        Files.writeString(file, "第一行\n第二行\n", StandardCharsets.UTF_8);
        String content = Files.readString(file, StandardCharsets.UTF_8);
        List<String> lines = Files.readAllLines(file, StandardCharsets.UTF_8);

        System.out.println(content);
        System.out.println("行数：" + lines.size());
    }
}
```

Path 表示路径，Files 提供静态文件操作。适合中小文件的 readString/readAllLines 会一次读入内存；大文件应逐行处理。使用 Files.lines 返回的 Stream 时也应通过 try-with-resources 关闭。

```java
long lineCount;
try (var lines = Files.lines(file, StandardCharsets.UTF_8)) {
    lineCount = lines.count();
}
```

### 10.2 控制台输入

```text
import java.util.Scanner;

Scanner scanner = new Scanner(System.in);
System.out.print("姓名：");
String name = scanner.nextLine();
System.out.print("年龄：");
int age = Integer.parseInt(scanner.nextLine());
System.out.println(name + " / " + age);
```

> Scanner 常见坑 nextInt 后紧接 nextLine 容易读到上一个换行。控制台小程序可以统一用 nextLine，再自行解析数字，输入边界更清楚。

### 10.3 java.time：不要使用老式 Date 处理新代码

```text
import java.time.LocalDate;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;

LocalDate today = LocalDate.now();
LocalDate nextWeek = today.plusDays(7);
DateTimeFormatter formatter = DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss");
System.out.println(nextWeek);
System.out.println(LocalDateTime.now().format(formatter));
```

LocalDate 只有日期，LocalDateTime 没有时区，Instant 表示时间线上的一点。跨时区系统应明确使用 ZoneId / ZonedDateTime，并避免依赖服务器默认时区。

## 11. Maven 与 JUnit：从单文件走向项目

### 11.1 为什么很快就需要构建工具

单文件练习可以直接 javac；项目一旦包含多个包、第三方依赖和测试，手动维护类路径会迅速变复杂。Maven 提供标准目录、依赖管理和构建生命周期。Gradle 也常见，但本节以 Maven 为例。

```text
student-scores/
├─ pom.xml
└─ src/
   ├─ main/java/com/example/scores/   # 正式代码
   └─ test/java/com/example/scores/   # 测试代码
```

### 11.2 最小 pom.xml

pom.xml（示例依赖版本固定，便于复现）

```xml
<?xml version="1.0" encoding="UTF-8"?>
<project xmlns="http://maven.apache.org/POM/4.0.0"
         xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
         xsi:schemaLocation="http://maven.apache.org/POM/4.0.0
         https://maven.apache.org/xsd/maven-4.0.0.xsd">
    <modelVersion>4.0.0</modelVersion>

    <groupId>com.example</groupId>
    <artifactId>student-scores</artifactId>
    <version>1.0-SNAPSHOT</version>

    <properties>
        <maven.compiler.release>17</maven.compiler.release>
        <project.build.sourceEncoding>UTF-8</project.build.sourceEncoding>
        <junit.version>5.10.2</junit.version>
    </properties>

    <dependencies>
        <dependency>
            <groupId>org.junit.jupiter</groupId>
            <artifactId>junit-jupiter</artifactId>
            <version>${junit.version}</version>
            <scope>test</scope>
        </dependency>
    </dependencies>

    <build>
        <plugins>
            <plugin>
                <groupId>org.apache.maven.plugins</groupId>
                <artifactId>maven-surefire-plugin</artifactId>
                <version>3.2.5</version>
            </plugin>
        </plugins>
    </build>
</project>
```

在项目根目录执行

```bash
mvn test
mvn package
```

Maven 首次构建需要联网下载依赖。测试作用域的 JUnit 不会进入正式运行时依赖。mvn package 默认生成普通 JAR，并不自动意味着可直接 java -jar 运行；可执行 JAR 还需配置入口及打包方式。

### 11.3 第一个 JUnit 5 测试

```java
import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

class BankAccountTest {
    @Test
    void depositIncreasesBalance() {
        BankAccount account = new BankAccount("A001");

        account.deposit(1_000);

        assertEquals(1_000, account.getBalanceInCents());
    }

    @Test
    void rejectsNonPositiveDeposit() {
        BankAccount account = new BankAccount("A001");

        assertThrows(IllegalArgumentException.class,
                () -> account.deposit(0));
    }
}
```

- 测试命名描述行为，不只写 test1、test2。
- 每个测试独立准备数据，不依赖执行顺序。
- 正常路径、边界值、非法输入都要覆盖；断言要验证结果，不只验证“没报错”。

## 12. 并发入门：先会安全使用线程池

> 可选章节 如果目标只是快速写控制台应用，本章可以后读。先掌握顺序程序、异常和集合，比过早学习并发更重要。

### 12.1 ExecutorService 与 Future

```java
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;

public class ConcurrentDemo {
    public static void main(String[] args) throws Exception {
        ExecutorService pool = Executors.newFixedThreadPool(4);
        try {
            Future<Integer> future = pool.submit(() -> 6 * 7);
            System.out.println(future.get()); // 等待结果：42
        } finally {
            pool.shutdown(); // 不再接收新任务，已有任务继续完成
        }
    }
}
```

### 12.2 共享可变状态才是核心难题

```text
import java.util.concurrent.atomic.AtomicInteger;

AtomicInteger counter = new AtomicInteger();
counter.incrementAndGet(); // 原子递增
int snapshot = counter.get();
```

- 两个线程同时执行 count++ 可能丢失更新，因为读取、加一、写回不是一个整体。
- 优先使用不可变对象、任务间不共享状态、并发集合和原子类。
- synchronized 可保护临界区，但锁范围、锁顺序和共享对象都需要一致设计。
- HashMap、ArrayList 不是线程安全集合；并发场景按需求使用 ConcurrentHashMap 等。
- Java 21+ 可了解虚拟线程，它适合大量阻塞式任务，但不会自动解决共享数据竞争。

## 13. 综合项目：学生成绩统计器

> 选做说明 这个控制台项目用于验证 Java 类、集合、异常和 JUnit 的综合掌握程度，不是当前 PlayEdu 任务的必做前置。若这些语法已经能在真实代码中读懂并完成小修改，不必先花几天重写整个项目；可在独立编码仍不熟练时再做。

这个项目把 record、封装、集合、Optional、Stream、异常和测试串在一起。先按原样运行，再完成扩展，不要一开始就增加图形界面或数据库。

### 13.1 项目结构

```text
student-scores/
├─ pom.xml                         # 使用第 11 章配置
└─ src/
   ├─ main/java/com/example/scores/
   │  ├─ Student.java
   │  ├─ StudentService.java
   │  └─ Main.java
   └─ test/java/com/example/scores/
      └─ StudentServiceTest.java
```

### 13.2 Student：用 record 建立合法值对象

Student.java

```java
package com.example.scores;

public record Student(String id, String name, int score) {
    public Student {
        if (id == null || id.isBlank()) {
            throw new IllegalArgumentException("学号不能为空");
        }
        if (name == null || name.isBlank()) {
            throw new IllegalArgumentException("姓名不能为空");
        }
        if (score < 0 || score > 100) {
            throw new IllegalArgumentException("成绩必须在 0～100 之间");
        }
    }

    public boolean passed() {
        return score >= 60;
    }
}
```

### 13.3 StudentService：集中管理业务规则

StudentService.java

```java
package com.example.scores;

import java.util.Comparator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;

public final class StudentService {
    private final Map<String, Student> studentsById = new LinkedHashMap<>();

    public void add(Student student) {
        Student previous = studentsById.putIfAbsent(student.id(), student);
        if (previous != null) {
            throw new IllegalArgumentException("学号已存在：" + student.id());
        }
    }

    public Optional<Student> findById(String id) {
        return Optional.ofNullable(studentsById.get(id));
    }

    public List<Student> findAll() {
        return List.copyOf(studentsById.values());
    }

    public List<Student> findPassed() {
        return studentsById.values().stream()
                .filter(Student::passed)
                .toList();
    }

    public double averageScore() {
        return studentsById.values().stream()
                .mapToInt(Student::score)
                .average()
                .orElse(0.0);
    }

    public Student topStudent() {
        return studentsById.values().stream()
                .max(Comparator.comparingInt(Student::score))
                .orElseThrow(() -> new IllegalStateException("没有学生"));
    }
}
```

> 为什么返回 List.copyOf 调用者不能通过返回值绕过 add 直接修改内部 Map，保护了学号唯一等业务规则。findPassed 的 toList 同样返回不可修改列表。

### 13.4 Main：组装与展示

Main.java

```java
package com.example.scores;

import java.util.Locale;

public class Main {
    public static void main(String[] args) {
        StudentService service = new StudentService();
        service.add(new Student("S001", "Lin", 92));
        service.add(new Student("S002", "Wang", 58));
        service.add(new Student("S003", "Chen", 85));

        System.out.printf(Locale.ROOT, "平均分：%.2f%n", service.averageScore());
        System.out.println("最高分：" + service.topStudent().name());
        System.out.println("及格人数：" + service.findPassed().size());

        service.findById("S002").ifPresentOrElse(
                student -> System.out.println("查到：" + student),
                () -> System.out.println("未找到")
        );
    }
}
```

### 13.5 StudentServiceTest：验证行为

StudentServiceTest.java

```java
package com.example.scores;

import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class StudentServiceTest {
    @Test
    void calculatesAverageAndFindsTopStudent() {
        StudentService service = new StudentService();
        service.add(new Student("S001", "Lin", 80));
        service.add(new Student("S002", "Wang", 100));

        assertEquals(90.0, service.averageScore(), 0.0001);
        assertEquals("Wang", service.topStudent().name());
    }

    @Test
    void rejectsDuplicateId() {
        StudentService service = new StudentService();
        service.add(new Student("S001", "Lin", 80));

        assertThrows(IllegalArgumentException.class,
                () -> service.add(new Student("S001", "Wang", 90)));
    }

    @Test
    void missingIdReturnsEmptyOptional() {
        StudentService service = new StudentService();

        assertTrue(service.findById("missing").isEmpty());
    }
}
```

### 13.6 运行与扩展

- 在 IntelliJ IDEA 中打开项目根目录，确认 Project SDK 为 17+，运行 Main.main。
- 在终端运行 mvn test，确认 3 个测试通过；再故意改坏一条规则，观察测试是否失败。
- 扩展 1：增加 updateScore(id, newScore)，找不到学生时抛出带学号的异常，并补测试。
- 扩展 2：保存为 CSV。第一版可限定姓名不含逗号和换行，避免假装完整实现 CSV 转义。
- 扩展 3：增加按分数降序、姓名升序的查询，使用 Comparator 链。
- 扩展 4：统计各分数段人数，尝试 groupingBy 或普通 Map 循环，并比较可读性。

## 14. C++ / Python 程序员最常见的坑

| 坑 | 错误直觉 | 正确做法 |
| --- | --- | --- |
| String 比较 | == 像 Python 一样比较内容 | 使用 equals 或 Objects.equals |
| 整数除法 | 7 / 2 自动得到 3.5 | 显式把至少一个操作数转 double |
| 数组输出 | println(array) 会打印元素 | Arrays.toString / deepToString |
| 集合修改 | List.of 返回的列表可以 add | 需要可变列表时复制到 ArrayList |
| 包装类型 | Integer 永远可用 == | 值比较使用 equals；注意 null 拆箱 |
| 浮点金额 | double 足够精确 | BigDecimal 字符串构造，或用最小货币单位整数 |
| 参数传递 | 引用参数等于 C++ T& | Java 按值传递引用；替换局部引用不影响调用者 |
| 资源释放 | GC 会及时关闭文件 | try-with-resources 明确关闭 |
| HashMap 键 | 只写 equals 就够了 | equals 与 hashCode 一致实现，键保持不可变 |
| Stream | 可以反复使用同一 Stream | 一次消费；需要再次处理就重新创建 |
| 静态滥用 | 为了 main 调用方便全部 static | 让对象承载状态，static 只用于真正类级成员 |
| 空指针 | 链式调用总能得到对象 | 明确 null 边界，查询返回值优先考虑 Optional |
| 异常吞噬 | catch 后程序更稳定 | 处理、补充上下文或继续抛出，不隐藏失败 |
| 字符串性能 | 所有 + 都必须换 Builder | 大量循环拼接才重点考虑；可读性优先 |

### 一个实用的排错顺序

- 编译失败：从第一条错误开始，核对行号、类型、方法签名、import 和 JDK 版本。
- 运行报错：读异常类型、第一条指向自己代码的栈帧，再向上看 cause。
- 结果不对：用最小输入复现；打印关键状态或设置断点，不要一次加很多无关输出。
- 测试偶发失败：检查共享可变状态、顺序依赖、时区、随机数、并发和外部资源。

## 15. 练习与参考答案

### 15.1 基础练习

| 编号 | 任务 | 验收点 |
| --- | --- | --- |
| 1 | 打印 1～100 的 FizzBuzz | 3 的倍数 Fizz，5 的倍数 Buzz，15 的倍数 FizzBuzz |
| 2 | 统计 int 数组的和、最大值、最小值 | 空数组不假装有最大值；可用 OptionalInt |
| 3 | 统计一段英文文本的词频 | 使用 Map.merge；再按键排序输出 |
| 4 | 实现 Rectangle 类 | 宽高必须为正；面积、周长；字段私有 |
| 5 | 用 Shape 接口/抽象类实现圆和矩形 | 通过 List<Shape> 多态计算总面积 |
| 6 | 编写泛型 second(List<T>) | 元素不足时抛 IllegalArgumentException |

### 15.2 进阶练习

| 编号 | 任务 | 验收点 |
| --- | --- | --- |
| 7 | 实现 parsePositiveInt | 非法格式保留原始异常 cause；非正数给出清晰消息 |
| 8 | 从学生列表筛选 80 分以上 | 按分数降序，返回姓名列表；尝试 Stream |
| 9 | 逐行读取 UTF-8 文件并统计非空行 | 资源可靠关闭；不一次读入超大文件 |
| 10 | 为 BankAccount 写测试 | 正常存款、零金额、负金额、溢出边界 |
| 11 | 扩展学生项目 | 实现 updateScore，并验证学号不存在的情况 |
| 12 | 用线程池并行计算多个平方 | 收集 Future 结果，最后 shutdown |

### 15.3 参考答案（先独立完成，再看）

#### 练习 1：FizzBuzz

```text
for (int i = 1; i <= 100; i++) {
    if (i % 15 == 0) System.out.println("FizzBuzz");
    else if (i % 3 == 0) System.out.println("Fizz");
    else if (i % 5 == 0) System.out.println("Buzz");
    else System.out.println(i);
}
```

#### 练习 2：数组统计

```java
int[] values = {4, 8, 2, 9};
int sum = Arrays.stream(values).sum();
OptionalInt max = Arrays.stream(values).max();
OptionalInt min = Arrays.stream(values).min();
System.out.println(sum);
max.ifPresent(System.out::println);
min.ifPresent(System.out::println);
```

#### 练习 3：词频

```java
Map<String, Integer> counts = new TreeMap<>();
for (String word : text.split("\\s+")) {
    counts.merge(word, 1, Integer::sum);
}
counts.forEach((word, count) -> System.out.println(word + "=" + count));
```

#### 练习 4：Rectangle

```java
public final class Rectangle {
    private final double width;
    private final double height;

    public Rectangle(double width, double height) {
        if (width <= 0 || height <= 0) {
            throw new IllegalArgumentException("宽高必须为正数");
        }
        this.width = width;
        this.height = height;
    }

    public double area() { return width * height; }
    public double perimeter() { return 2 * (width + height); }
}
```

#### 练习 5：多态求总面积

```text
double totalArea = 0;
for (Shape shape : shapes) {
    totalArea += shape.area();
}
```

#### 练习 6：泛型 second

```java
static <T> T second(List<T> items) {
    if (items.size() < 2) {
        throw new IllegalArgumentException("至少需要两个元素");
    }
    return items.get(1);
}
```

#### 练习 7～12：关键提示

- 练习 7 可直接复用第 8 章实现，并用 assertThrows 同时测试非数字、0、负数。
- 练习 8：students.stream().filter(s -> s.score() >= 80).sorted(Comparator.comparingInt(Student::score).reversed()).map(Student::name).toList()。
- 练习 9：try (var lines = Files.lines(path, UTF_8)) { long n = lines.filter(line -> !line.isBlank()).count(); }。
- 练习 10：溢出测试可让余额接近 Long.MAX_VALUE，再通过反射并不可取；更好的是将“最大允许余额”做成可配置规则，或用纯计算方法便于测试。
- 练习 11：先 findById(...).orElseThrow，再创建新 Student 替换 Map 中的值；record 不可直接修改 score。
- 练习 12：pool.submit(() -> n * n) 返回 Future<Integer>；收集后逐个 get，finally 中 shutdown。

## 16. MySQL、MyBatis 与 PlayEdu 数据访问

这一章服务当前的 MySQL / MyBatis 学习和 PlayEdu 小任务。目标不是立刻成为 DBA，而是能写可读的查询、预测行数、理解事务边界，并把 Mapper 接口、XML 和业务代码对应起来。

### 16.1 先分清这些机制各自解决什么问题

| 机制 | 解决的问题 | 不能拿它代替什么 |
| --- | --- | --- |
| JOIN | 把多张表按关联条件组合，查询学员、部门、时长等信息 | 不能替代权限条件；关联键错误会造成重复行 |
| LEFT JOIN | 保留左表记录，即使右表没有匹配数据 | 若在 WHERE 中过滤右表字段，可能把无匹配行再次排除 |
| GROUP BY / 聚合 | 按班级、学员、日期等口径计算数量、总和、平均值 | 不能在未确认统计粒度时直接 COUNT 关联后的行数 |
| LIMIT | 只返回当前页或限制排行榜条数 | 不能代替 ORDER BY；列表分页和总数统计要使用一致口径 |
| 事务 | 让同一业务中的多个写入共同成功或共同回滚 | 不能自动防止所有并发重复，也不能替代唯一约束 |
| 唯一键 | 从数据库层阻止同一学员重复领取同一课时等重复记录 | 不能代替业务提示；捕获冲突后仍要处理响应和幂等 |
| 原子更新 | 避免“先查余额再覆盖写入”造成并发丢失更新 | 不能替代流水记录；余额变化仍需要可审计依据 |
| 索引 / EXPLAIN | 帮助判断查询是否利用索引、扫描多少行、是否排序或临时表 | 不是索引越多越好，也不能只看耗时一次就下结论 |

### 16.2 JOIN 练习：先预测，再执行

下面是排行榜场景的结构示意，字段名、日期字段和部门条件以 PlayEdu 实际表结构及 Mapper 为准。它只用于说明 JOIN 和日期条件的位置，不要拿到共享数据库直接执行写入。

只读示意：保留班级中没有学习时长的学员

```sql
SELECT u.id AS user_id,
       u.name,
       COALESCE(SUM(s.learn_seconds), 0) AS total_seconds
FROM users u
LEFT JOIN user_learn_duration_stats s
       ON s.user_id = u.id
      AND s.stat_date >= '2026-12-01'
      AND s.stat_date <  '2026-12-08'
WHERE u.dep_id = 9201
GROUP BY u.id, u.name;
```

- 执行前先写预测：会返回哪些学员？没有时长的学员显示 NULL 还是 0？
- 如果把 s.stat_date 的条件从 ON 移到 WHERE，零数据学员还会保留吗？先用逻辑预测，再用本地测试库验证。
- 如果一个学员在日期范围内有多条统计记录，SUM 的粒度是否符合“总学习时长”？
- 如果 JOIN 后列表行数变多，先检查一对多关系，不要急着用 DISTINCT 或改 COUNT 掩盖问题。

### 16.3 聚合、分页和总数必须使用同一口径

分页列表的 data.size() 是当前页实际条数，total 是满足相同筛选条件的总记录数。两者可以不同，但过滤、联查和数据归属口径必须一致。学习轨迹中已经出现过“孤立学习记录导致列表和总数偏差”的真实案例，正确方向是统一查询片段和关联口径，而不是只把总数改小。

- 先写不带 LIMIT 的查询，确认结果的一行代表什么：一条学习记录、一个学员，还是一个课时。
- COUNT 前先确认 JOIN 是否可能让一行变成多行；必要时按主表主键计数或先聚合右表。
- 日期区间优先核对是否采用左闭右开，例如 [2026-12-01, 2026-12-08)，避免边界日期重复或遗漏。
- ORDER BY 要能稳定排序；存在并列时，可增加唯一主键作为次序，避免翻页顺序漂移。
- PageHelper 或 MyBatis-Plus 分页插件会改写 SQL 时，要同时检查列表 SQL、COUNT SQL 和实际参数。

### 16.4 事务、唯一约束与并发：用真实场景理解

学分链路是理解这些概念的好例子：课时完成记录、课程进度、学分流水和学员余额属于同一业务结果，需要事务保证共同成功或回滚；同一课时的重复发放需要唯一键兜底；余额更新需要原子操作避免并发覆盖；流水则保留每次变化的依据。

原子更新与唯一约束各自承担不同职责

```text
-- 仅表达思路，不是可直接执行的 PlayEdu 变更 SQL。
UPDATE user_credit
SET balance = balance + #{amount}
WHERE user_id = #{userId};

-- 唯一约束的业务含义示例：
-- 同一学员 + 同一课时的完成 / 发放记录只能存在一条。
```

> 实验边界 提交、回滚和并发实验只在本地一次性测试库进行。不要在共享或生产库练习“先删数据再恢复”，不要重复执行历史迁移、backfill 或 Mock install 脚本。

### 16.5 Mapper 接口、XML 与 MyBatis-Plus 怎样对应

PlayEdu 中，简单 CRUD 可以直接使用 MyBatis-Plus 的 BaseMapper，复杂权限查询、动态条件和聚合统计通常写在 XML。读一条新 Mapper 查询时，按下面顺序定位：

- 找到 Mapper 接口方法，确认方法名、参数类型、返回类型和 @Param 名称。
- 在同名 XML 中找到 namespace + id：namespace 对应接口全限定名，id 对应方法名。
- 看 resultType 或 resultMap：字段如何映射到 DTO / 实体，下划线转驼峰是否由项目配置开启。
- 看 <if>、<where>、<foreach> 等动态 SQL：参数为 null、空集合或多值时分别拼出什么。
- 最后回到 Service：谁传入当前用户、部门、日期和分页参数？数据权限是否在 SQL 中生效？

你已经在 CourseMapper.openCoursesAndShow 上做过一次独立迁移检验：接口签名、namespace / id、resultType、驼峰映射和动态 SQL 都能对应起来。后续换一条新 SQL 时仍按这个顺序，不重复背定义。

### 16.6 索引与 EXPLAIN 先看四项

| 观察项 | 先回答的问题 |
| --- | --- |
| type | 是至少按索引范围查找，还是出现全表扫描？不要只背 system / const / ref 等等级。 |
| key | 实际选择了哪个索引？与 WHERE、JOIN、ORDER BY 的字段是否匹配？ |
| rows | 预估需要检查多少行？数据量很小时，全表扫描未必是实际瓶颈。 |
| Extra | 是否出现 Using filesort、Using temporary 等信息？它们只是线索，不等于必须立即优化。 |

先在本地测试库对真实查询执行只读 EXPLAIN，再决定是否需要索引。新增索引前要区分权限过滤字段、关联字段、日期字段和排序字段，并考虑写入成本与现有索引，不凭感觉堆叠。

### 16.7 对应任务卡

> SQL-01（主体练习已完成，2026-12-07 至 2026-12-08）：零数据学员排行榜。已完成 LEFT JOIN 对比、日期区间选择，并在提示下完成 COUNT / DISTINCT / COALESCE 统计；完整 SQL 仍依赖骨架，不再重复刷同一练习。
>
> 下一步 SQL-02：审查一条统计 SQL 的业务口径。先预测一对多 JOIN、NULL、日期条件或分页可能造成的错误，再用本地合成数据和明细查询验证；提交“预期、实际、问题原因、修正方案、未覆盖场景”。只使用本地一次性测试库，不修改共享数据。

## 17. Spring Boot 请求链路、分层架构与测试

这一章把 Java 语法、Spring 概念和真实调试串起来。目标是能从页面或接口入口定位到数据层，在现有结构、同类实现或 AI 提示的帮助下完成边界明确的局部修改，并用测试和 diff 证明改动符合预期。当前不要求从零设计并写出完整业务模块。

### 17.1 一条请求经过哪些层

PlayEdu 典型调用链

```text
React 页面 / API 模块
        ↓ HTTP + JSON
Controller：接收参数、获取登录身份、调用 Service
        ↓
Service：业务规则、权限判断、事务边界、异常处理
        ↓
Mapper / MyBatis XML：执行 SQL
        ↓
MySQL → 返回实体或 DTO → 统一响应 → 页面更新状态
```

- 新功能先确认数据归属：当前用户是谁，能访问哪个班级、课程或收藏记录。
- 登录身份从 Sa-Token / FCtx 等服务端上下文获取，不能信任前端自行传入的 userId。
- Controller 负责协议适配，Service 负责业务规则；不要为了少写一层就把所有逻辑堆进 Controller。
- DTO / VO 用来表达接口需要的字段，避免把数据库实体和敏感字段直接返回给前端。
- 修改后要沿链路检查：请求参数、Service 分支、SQL 条件、响应结构和页面状态是否都受影响。

### 17.2 参数校验：Controller 与 Service 各守一层

Controller 校验拦截非法 HTTP 请求，Service 校验保护业务入口，防止其他调用方绕过 Controller。两者不是重复劳动，但具体异常如何变成统一 HTTP 响应，要先看项目已有的全局异常处理和返回类型。

Service 层边界保护示意

```java
if (page < 1 || size < 1) {
    throw new ServiceException("分页参数不合法");
}
```

Jakarta Validation 注解示意；接入前确认项目依赖与写法

```java
public record PageQuery(
        @Min(value = 1, message = "page 不能小于 1")
        Integer page,

        @Min(value = 1, message = "size 不能小于 1")
        @Max(value = 100, message = "size 不能超过 100")
        Integer size
) {
}
```

在 Spring Boot 3 中通常使用 jakarta.validation，而不是旧的 javax.validation。@Valid / @Validated 应该加在哪里、Controller 类是否需要 @Validated，以及校验异常由谁处理，要照着项目现有模式确认，不要新增一套与现有响应不兼容的异常结构。

### 17.3 异常与测试：预期异常也是通过

示意：按实际方法签名和参数调整

```java
assertThrows(ServiceException.class,
        () -> service.learningTracks(currentUserId, 0, 10));
```

- 先写预期：page = 0 时应该返回空列表、自动纠正，还是抛出业务异常？需求没明确时先确认，不要自行选择。
- assertThrows 捕获到预期异常，说明该边界测试通过；控制台打印异常堆栈不等于测试失败。
- 正常分页回归仍然要跑，防止只验证异常分支却破坏原有功能。
- 单项测试通过只代表该测试场景；整个测试类通过也不等于全量回归或浏览器验收完成。
- 测试方法名应表达场景和预期，例如 rejectsZeroPage、keepsZeroDurationMember，而不是 test1、test2。

### 17.4 单元测试、集成测试和浏览器验收分别证明什么

| 验证方式 | 适合证明 | 不能单独证明 |
| --- | --- | --- |
| 单元测试 | Service 的分支、边界、异常和 Mock 后的协作逻辑 | 真实 SQL、数据库约束和事务一定正确 |
| Mapper / XML 测试 | 动态 SQL 绑定、字段映射和查询结果 | 完整 HTTP 权限与页面交互 |
| 真实 MySQL 集成测试 | SQL、唯一键、事务回滚、并发和真实数据库行为 | 浏览器中的加载状态、显示精度和竞态保护 |
| Maven package | 编译、测试和打包流程能否产出 JAR | 部署环境配置、容器健康和线上数据正确 |
| 浏览器验收 | 用户流程、页面展示、请求状态和既有功能回归 | 所有异常分支、并发和未覆盖账号场景 |

### 17.5 Debug 与排错顺序

- 先复现并写预期：输入是什么、期望什么、实际是什么；只有“报错了”不足以定位。
- 读第一条关键原因：先看异常类型、消息和 Caused by，再找第一条指向自己项目代码的栈帧。
- 判断层次：编译失败看类型、import、JDK 和 Lombok；数据库认证失败看运行配置；结果错误看参数、分支和 SQL。
- 设置少量断点：先在 Controller 入口或 Service 方法确认参数，再逐步看关键集合、当前用户、部门和 SQL 结果。
- 一次只改一个变量：改完重新复现并运行相关测试；不要同时改 SQL、配置和前端后猜测是哪一处生效。
- 保留证据：记录测试名称、通过数量、关键截图或实际 SQL 结果，并明确未运行的回归范围。

### 17.6 一个可复用的小任务闭环

| 步骤 | 你要交付的内容 |
| --- | --- |
| 需求 | 一句话说明输入、输出、边界和不在范围内的内容 |
| 定位 | 列出涉及的 Controller、Service、Mapper / XML 和测试类 |
| 预测 | 修改前写出正常与异常场景的预期，必要时先复现旧问题 |
| 最小修改 | 只改完成任务必需的文件，不做全量格式化或无关重构 |
| 验证 | 运行相关测试；需要时执行只读 SQL、接口测试和浏览器回归 |
| 审查 | 查看 git diff，说明每个文件为什么改，检查密钥和无关产物 |
| 复盘 | 标记独立完成、提示后完成或未完成，列出尚未覆盖的场景 |

### 17.7 从调用链走到架构：先看边界和依赖

调用链回答“一次请求怎样流动”，架构还要回答“代码为什么这样分、模块怎样协作、改动会影响哪里”。当前先掌握下面三种视图，不把微服务组件清单当成架构。

| 视图 | 重点 | 要回答的问题 |
| --- | --- | --- |
| 分层视图 | Controller、Service、Mapper、XML、DTO / Entity | 请求、业务规则、SQL 和数据转换分别在哪里；哪一层承担了过多职责 |
| 模块视图 | 课程、班级、学员等真实业务包及其依赖 | 功能属于哪个模块；模块通过什么方式协作；是否存在循环依赖或跨模块直接修改其他模块数据 |
| 部署视图 | 前端、后端 JAR、MySQL、容器、端口、数据卷和环境配置 | 请求和数据实际经过哪些进程；配置与持久化数据在哪里；重启或重建会影响什么 |

分析一个窄模块时按四步进行：

1. 选一个入口接口，画出 Controller → Service → Mapper / XML → 表的调用链。
2. 标出它属于哪个业务模块，以及它依赖哪些模块、Service、Mapper 或数据表。
3. 标出登录身份、数据权限、参数校验、业务规则和事务边界分别落在哪里。
4. 假设修改一个查询条件、字段或业务判断，列出受影响的接口、表、测试、前端页面和回归流程。

发现 Controller 直接拼接复杂 SQL、业务规则散落、循环依赖或跨模块改表时，先结合真实调用验证它是不是风险，不要为了追求“架构整洁”立即进行大规模重构。架构是否合理，要结合业务规模、团队规范、测试覆盖和改动成本判断。当前不提前学习服务注册发现、网关、配置中心、消息队列、分布式事务和 Kubernetes；实际项目采用时再按真实任务补。

## 18. Git、Linux 与 Docker：安全协作和排错

这一章不重讲安装和基础命令，只保留当前真实协作、部署与排错所需的安全顺序。涉及 PlayEdu 的 FinalShell 上传、远程命令、部署和远程排查，仍由你本人执行。

### 18.1 Git 先保证方向和 diff 正确

查看工作区、暂存区、历史和远端更新

```bash
git status
git diff
git diff --staged
git log --oneline -5
git fetch origin
```

- pull / merge / rebase 前先确认是否有未提交修改；不清楚时先停下来查看状态，不盲目处理冲突。
- PR 的 base 是要合入的目标分支，compare 是你的来源分支；不要把方向选反。
- 提交前只暂存本次任务相关文件，检查新增、删除和格式化改动，不提交 .env、密码、数据库散列、salt、日志和构建产物。
- 已经推送的密钥即使后来从文件删除，也可能仍留在历史中；发现后应按平台流程轮换密钥，而不是只删除当前文件。
- 未经明确确认，不执行 commit、push、merge、reset、checkout、clean、stash 等改变真实仓库状态的操作；学习时可在专用练习仓库进行。

一次合格的 diff 审查至少回答：改了哪些文件？每行改动是否与需求有关？测试和文档是否同步？有没有无关格式化、敏感信息或临时调试代码？

### 18.2 Linux 排错先只读观察

按实际服务和权限调整；先观察，不急于重启或删除

```bash
pwd
ls -lah
ps -ef | grep java
ss -lntp
df -h
free -h
journalctl -n 200 --no-pager
docker ps
docker logs --tail=200 <container>
```

| 现象 | 优先检查 |
| --- | --- |
| 页面打不开 | Nginx / 前端容器状态、端口监听、后端健康检查、防火墙或安全组 |
| 接口报 500 | 后端日志最近的 Caused by、请求参数、数据库连接和异常栈 |
| 数据不对 | 先确认连接的是哪个环境、哪个库，再用只读 SQL 核对数据和统计口径 |
| 容器反复重启 | docker ps 状态、退出原因、容器日志、配置和依赖服务是否就绪 |
| 磁盘不足 | df -h 查看文件系统，再定位大文件；不要直接删除不认识的数据卷或数据库文件 |

### 18.3 Docker 先分清镜像、容器、数据卷和源码

- 镜像：包含运行环境和应用产物的只读模板；重新构建镜像才会更新其中的 JAR。
- 容器：镜像的一个运行实例；替换容器不等于修改镜像外的源码目录。
- 数据卷：保存数据库等需要持久化的数据；删除数据卷可能造成不可恢复的数据丢失。
- 端口与网络：宿主机端口、容器端口和服务之间的服务名要分别核对，不能把 localhost 当成另一个容器。
- 部署产物：Windows 构建的新 JAR 与虚拟机旧源码可能不一致。当前运行逻辑来自实际部署的 JAR，不能用旧源码反推线上行为。

> 安全红线 不执行未确认的 docker compose down、docker system prune、删除数据卷或清理数据库；不重复执行已经成功的迁移和初始化脚本。排错优先使用状态、日志、健康检查和只读查询。

### 18.4 部署完成需要哪些证据

备份和文件上传只是步骤，不等于部署成功。至少区分并记录：服务进程或容器是否正常、健康接口是否就绪、日志是否仍有启动异常、数据库连接是否指向预期环境、关键页面和一个真实业务流程是否通过。单项成功不能替代其他验证。

## 19. Python 工程化：从语法到可测试的小服务

本章是后续 Agent 开发的工程化预备内容，当前项目准备期不要求提前完成。正式启动 Agent 方向并确定使用 Python 后，重点不是再刷一遍变量和循环，而是能组织模块、管理依赖、处理异常、编写测试、读取配置并运行一个小服务。你在 E:/python/.venv 已有通用虚拟环境，但每个独立项目仍建议使用自己的环境；DeepTutor 的 .venv 不要拿来跑练习项目。若实际项目使用 Java，则优先使用 Java 技术栈，不同时铺开 Python 和 Java 两套应用开发。

### 19.1 Java 经验怎样迁移到 Python

| Java | Python | 迁移时注意 |
| --- | --- | --- |
| 强类型编译检查 | 类型标注 + 静态检查 / 测试 | 标注不会自动在运行时强制校验；外部输入仍需验证 |
| Maven / Gradle | venv + pip / uv，pyproject.toml 或 requirements | 锁定依赖并区分项目，不把所有包装进系统 Python |
| public class 与入口 | 模块、包、函数和 if __name__ == '__main__' | 不要把所有逻辑写进一个脚本，也不要过度设计接口层 |
| JUnit | pytest | 测试函数和断言要表达正常、边界与失败场景 |
| checked exception 体系 | 异常对象与 try / except | 不要 except Exception: pass；补充上下文或继续抛出 |
| Spring Boot | FastAPI + Pydantic | 路由、请求模型、业务层和错误响应仍需要分层 |

### 19.2 一个可复现项目的最小结构

```text
python-ai-lab/
├─ .venv/                 # 不提交 Git
├─ src/
│  └─ score_tool/
│     ├─ __init__.py
│     └─ stats.py
├─ tests/
│  └─ test_stats.py
├─ .env                   # 只保存在本地，不提交
├─ .gitignore
├─ requirements.txt       # 或 pyproject.toml
└─ README.md
```

Windows 下使用项目自己的解释器

```python
py -3.13 -m venv .venv
.venv\Scripts\python.exe -m pip install -r requirements.txt
.venv\Scripts\python.exe -m pytest -q
```

### 19.3 类型、异常和测试放在同一个小工具里

stats.py：明确输入、输出和空列表边界

```python
def average(scores: list[int]) -> float:
    if not scores:
        raise ValueError("scores 不能为空")
    return sum(scores) / len(scores)
```

test_stats.py：一个正常场景和一个边界场景

```python
import pytest
from score_tool.stats import average

def test_average_returns_mean():
    assert average([80, 90]) == 85

def test_average_rejects_empty_list():
    with pytest.raises(ValueError, match="不能为空"):
        average([])
```

- 文件处理使用 pathlib，编码明确写 UTF-8；JSON 解析失败时指出文件和原因。
- 配置从环境变量或本地 .env 读取，.env 加入 .gitignore；密钥不写进代码、文档和截图。
- 日志记录关键步骤和错误，不记录 API Key、隐私数据或完整敏感请求。
- 先做命令行 JSON 处理工具，再做 HTTP 客户端，最后进入 FastAPI；不要第一天就同时学异步、Docker、数据库和前端。

### 19.4 FastAPI 只先掌握最小服务

```python
from fastapi import FastAPI

app = FastAPI()

@app.get("/health")
def health() -> dict[str, str]:
    return {"status": "ok"}
```

随后再增加请求 / 响应模型、参数校验、业务层、统一错误结构和接口测试。async / await 主要解决 I/O 等待问题，不是写上 async 就自动变快；先能解释一次请求在等待什么，再学习异步细节。

## 20. 大模型 API、RAG 与岗位 Agent：后续方向的最小知识

本章保留为长期路线和查阅材料，不是当前 8 周准备期必须完成的任务。当前先补数据库、Spring Boot、Docker 和代码读改判；正式进入 Agent 阶段后，再根据实际项目选择 Python 或 Java。学习顺序应是“能控制的小程序”优先于“复杂框架”，评估、权限、日志和停止条件不是最后附加项，而是 Agent 能用于具体岗位的前提。

### 20.1 先理解一次模型调用

| 概念 | 你需要能解释什么 |
| --- | --- |
| 消息与角色 | system / user / assistant 等消息如何组成上下文，系统约束与用户输入不是同一层 |
| Token 与上下文 | 输入、输出和历史都会占用上下文；Token 不等于字符，成本与模型和用量有关 |
| 流式输出 | 响应逐段返回，适合改善等待体验；结构化处理和完整日志仍要考虑最终完整结果 |
| 超时、限流与重试 | 网络错误、限流和服务端错误可按有限次数退避重试；参数错误、鉴权错误不应盲目重试 |
| 结构化输出 | 让模型返回可解析结构，再用 Pydantic 等校验；模型说“符合 JSON”不等于一定合法 |
| 评估与成本 | 用小型合成数据集比较正确性、失败类型、延迟和 Token，而不是只展示一次成功问答 |

### 20.2 工具调用的核心是一个受控循环

伪代码：先手写最小循环，再考虑 Agent 框架

```text
for step in range(max_steps):
    response = call_model(messages, tools=tool_schemas)

    if response.is_final:
        return response.text

    call = response.tool_call
    validate_arguments(call.arguments)       # 参数、权限、数据范围
    result = execute_simulated_tool(call)    # 高风险动作先等待人工确认
    messages.append(tool_result(call.id, result))

raise StepLimitExceeded("达到最大步数，任务未完成")
```

- 工具 Schema 只暴露必要参数；先写允许和禁止清单，不让模型直接执行任意 Shell、删除文件、支付或外发内容。
- 设置最大步数、超时和上下文预算；处理重复调用、工具失败、无效参数和无法完成。
- 写入、删除、外发等动作先展示计划并等待人工确认；默认拒绝高风险操作。
- 模拟工具和模拟模型可用于自动化测试，避免每次测试都依赖付费 API 和不确定输出。
- 记录模型决策、工具参数摘要、结果、延迟和错误，并对敏感字段脱敏。

### 20.3 RAG 的主线是检索证据，不是“接一个向量库”

```text
公开 / 合成文档
  → 读取与元数据（来源、标题、位置）
  → 切分与重叠
  → Embedding / 索引
  → TopK 检索与元数据过滤
  → 把证据和问题交给模型
  → 回答 + 来源引用；无可靠证据时拒答
```

| 失败位置 | 典型表现 | 先做什么 |
| --- | --- | --- |
| 文档读取 | 内容缺失、乱码、表格结构丢失 | 检查解析结果和来源元数据 |
| 切分 | 答案被切断，或块内混入多个无关主题 | 比较块大小和重叠，观察证据是否完整 |
| 检索 | 正确片段不在 TopK，或被相似但无关内容挤掉 | 检查查询、过滤、TopK、相似度和关键词混合检索 |
| 生成 | 检索到了证据但回答错误、编造或引用不支持结论 | 检查上下文、提示词、引用校验和拒答行为 |

第一版只选一种本地向量工具和公开 / 合成文档，先跑通导入、切分、检索、回答和引用，再考虑重排序、混合检索和服务化。准备约 20 条有标准来源的问题，分别记录检索命中、回答正确、引用有效和无答案拒答情况。

### 20.4 DeepTutor 在这条路线中的位置

DeepTutor 可以作为课程资料、学习笔记和题库的本地 RAG 辅助工具，但它不替代你亲手写 Python、调试 SQL 和完成项目。当前它的应用与数据在本机，模型调用仍取决于你配置的在线 Provider；只有本地模型方案才能做到完全离线。不要把 PlayEdu 私有代码、真实用户数据、密钥或未公开资料导入未经确认的在线模型或外部知识库。

### 20.5 一岗一个：岗位数据、用户内容与评测

面向具体岗位的 Agent 不是把通用聊天框接上所有工具，而是先限定服务对象、任务范围和数据边界。例如，同样是教学场景，“根据课程资料回答学员问题”和“辅助统计班级学习时长”需要的知识、数据库权限、工具和验收样本并不相同。

| 环节 | 需要想清楚的问题 | 最低工程要求 |
| --- | --- | --- |
| 岗位边界 | 服务谁、处理哪类任务、明确不能做什么 | 写清输入、输出、禁用操作和转人工条件 |
| 业务资料与样例 | 哪些制度、文档、问答和历史案例可以作为“训练数据” | 来源合法、版本清楚、脱敏，并区分参考资料、示例和评测集 |
| 用户内容读取 | 用户上传的是什么格式，表格、扫描件和长文档怎样解析 | 检查编码、解析失败、空内容、页数和大小；保留文件名、位置等来源元数据 |
| 数据检索与业务查询 | 应该查知识库还是业务数据库，数据范围由谁决定 | 使用后端登录身份和权限过滤，参数绑定，限制返回字段与行数，不开放任意 SQL |
| 工具执行 | 哪些动作只读，哪些会写入、删除或对外发送 | 工具白名单、参数校验、最小权限、审计日志和高风险操作人工确认 |
| 评测迭代 | 怎样判断答案、引用或工具调用真的正确 | 建立岗位任务集，记录成功、无答案、工具失败、越权、取消和达到步数上限等案例 |

这里的“训练数据”通常先指业务资料、示例输入和评测数据的整理，不等于修改模型参数。只有明确需要微调或强化学习时，才另外研究训练数据格式、训练框架、算力和评估方法，不能把“导入几份文档”说成已经训练了模型。

用户上传的文档和网页内容都属于不可信输入。解析、切分和检索时要保留权限与来源，防止通过文档中的指令诱导 Agent 忽略规则、读取其他用户资料或调用危险工具。第一版只接入一个窄岗位、少量安全工具和合成或公开数据，再逐步增加真实业务数据。

## 21. 数据结构与操作系统：按需连接，不另开主线

你已经学过一部分数据结构和操作系统，这些内容可以帮助理解后端代码，但当前不需要转向算法竞赛或内核开发。遇到具体问题时，回到对应章节补一小块，并做一个可观察的小实验。

| 已接触内容 | 与后端 / AI 的连接 | 可以回答的问题 |
| --- | --- | --- |
| 数组、线性表 | ArrayList、连续存储、扩容和随机访问 | 为什么 get 快、中间插入可能移动元素？ |
| 链表 | 队列、链表边界和指针 / 引用操作 | 空链表、单节点和删除头节点为什么容易出错？ |
| 哈希表 | HashMap、Set 去重、缓存和唯一键 | equals / hashCode 为什么要一致？哈希冲突是什么？ |
| 树与哈夫曼编码 | 层次结构、搜索树和数据库索引的前置概念 | 为什么索引能减少扫描？树高与查找次数有什么关系？ |
| 图的邻接矩阵 / 表 | 依赖关系、权限关系和后续图遍历 | 当前只学过存储时，不默认已掌握 BFS / DFS、最短路径 |
| 进程与线程 | Linux 服务、Java 线程池、并发任务和资源开销 | 进程和线程各自拥有什么？共享状态为什么需要保护？ |
| 系统调用 | 应用读写文件、网络和操作系统资源的入口 | 为什么普通业务代码不能直接操作所有硬件和内核资源？ |

后续继续学图遍历、查找排序、调度、内存、文件系统或同步互斥时，仍以学校课程、面试基础和真实代码需要为限，不重复从头刷已学课程。

## 22. 个人任务卡与能力验收

下面是从当前准备期和后续 Agent 路线抽取的任务卡，用来替代固定天数打卡。每次只选一张，完成后把代码、SQL、测试结果或问题报告位置记入《学习能力与项目实践记录》。不要为了刷任务卡同时开多个方向，已经完成的主体练习不重复布置。

### 22.1 任务卡与当前优先级

| 编号 | 时机 / 状态 | 任务 | 需要留下的证据 | 范围边界 |
| --- | --- | --- | --- | --- |
| SQL-01 | 主体已完成，仍有提示成分 | 排行榜 JOIN、日期边界与零数据学员 | 已有 LEFT JOIN、日期和聚合结果；完整 SQL 仍依赖骨架，按“提示下完成”记录 | 本地测试库；不重复刷同一练习 |
| SQL-02 | 当前优先 | 审查统计 SQL 的行数放大、NULL、日期或分页口径问题 | 预测、明细与聚合结果、问题原因、修正前后对照、未覆盖场景 | 只读或本地合成数据；不修改共享数据 |
| DB-01 | 数据库第 3—4 周 | 为简单业务设计表、主键、唯一约束和关系 | 表结构、字段与约束理由、重复写入或边界数据的验证结果 | 本地测试库；不做生产迁移 |
| TX-01 | 数据库第 3—4 周 | 分析事务、原子更新或幂等案例 | 预期、提交 / 回滚结果、异常传播分析、重复请求验证 | 一个窄场景；不自行设计复杂资金或库存方案 |
| IDX-01 | 数据库第 5—6 周 | 对真实查询做只读 EXPLAIN | 关键执行计划字段、索引是否合理、是否需要优化的判断 | 小数据量不盲目优化；不直接改生产索引 |
| MAP-01 | 遇到陌生查询时 | 走通一条尚未分析过的 Mapper 查询 | 接口方法、namespace / id、参数、动态 SQL 和返回映射说明 | 只读现有代码，不重讲已掌握概念 |
| WEB-01 | 需要补框架链路时 | 跟踪一个尚未分析过的短接口 | Controller → Service → Mapper / XML 图，以及登录身份和权限位置 | 不重复已验收链路，不展开全部框架源码 |
| ARCH-01 | 框架 / 架构日，可与 WEB-01 合并 | 分析一个真实窄模块的分层、模块依赖、权限 / 事务边界和部署关系 | 一张调用链图，加简要模块职责 / 依赖或部署说明；写出一个小改动的影响范围和回归点 | 只分析窄模块，不做大规模重构，不提前展开微服务组件 |
| TEST-01 | 第 7—8 周或真实修改时 | 为一个边界条件审查或补充测试 | 输入与预期、正常 / 异常测试结果、未覆盖场景 | 可由 AI 生成测试脚手架，用户定义预期并审查 |
| BUG-01 | 真实问题出现时 | 定位一个真实或可复现的问题 | 预期 / 实际、第一条关键异常、定位层次、修复理由和回归范围 | 一次只改一个原因，不顺手重构 |
| GIT-01 | 真实项目协作需要时 | 完成一次分支、diff 审查与 PR 闭环 | base / compare、diff 审查、测试记录、无敏感信息确认 | 未经确认不提交、推送或处理真实仓库 |
| OPS-01 | Docker 第 5—6 周 | 一次容器、日志和数据库环境只读检查 | 容器 / 进程、日志、端口、数据卷和健康接口核对结果 | FinalShell 由用户操作；不删数据卷，不执行未确认的 down / prune |
| PY-01 | Agent 阶段且选用 Python 时 | 带测试的 JSON 统计小工具 | 项目结构、异常处理、至少两项 pytest 和 README 运行步骤 | 当前不提前启动；不引入多框架 |
| AI-01 | Agent 基础阶段 | 受控工具调用最小循环 | 参数校验、步数上限、模拟工具、一次成功和一次失败轨迹 | 不开放任意 Shell、删除、支付或外发 |
| RAG-01 | Agent 数据与检索阶段 | 带引用的最小文档问答 | 导入 / 切分 / 检索 / 回答流程、来源引用、无答案和解析失败测试 | 只用公开、合成或已获授权的文档 |
| AGT-01 | 长期综合任务 | 一个窄岗位的专精 Agent | 岗位边界、用户内容或业务数据接入、权限、审计、评测集、失败案例和部署说明 | 一岗一个；不追求通用全能，不开放高风险任意操作 |

### 22.2 每张任务卡的复盘模板

```text
任务编号：
今日唯一目标：
我的预测：
实际结果：
关键证据（代码 / SQL / 测试 / 截图 / diff 路径）：
掌握程度：独立完成 / 提示后完成 / 尚未完成
仍未覆盖的场景：
下一次只需要补的一个问题：
```

### 22.3 项目准备期能力检查不看“看了多少”

| 能力 | 达到当前要求的参考表现 | 当前记录提醒 |
| --- | --- | --- |
| 打开与运行 | 能选择正确模块和 JDK，运行相关测试并读懂结果 | 已有 IDEA 与真实 MySQL 测试经历，仍需减少对运行配置提示的依赖 |
| 调用链定位 | 能找到接口、Service、Mapper 和 XML，说明参数来源、登录身份和权限位置 | 已有多条真实链路和一次 Mapper 迁移检验；不重复已掌握内容，也不扩大为所有模块都能独立定位 |
| 架构与影响分析 | 能说明窄模块的分层职责、依赖方向、权限和事务边界，并预估小改动影响的接口、表和回归范围 | 当前重点补充模块依赖、部署视图和改动影响证据；不要求独立设计微服务或大规模重构方案 |
| SQL 查询与判断 | 能读懂简单 SELECT / JOIN / GROUP BY，预测行数，核对统计口径；复杂查询可参考骨架或 AI，但能识别关键风险并验证 | 已完成 LEFT JOIN、日期边界和提示下的聚合练习；分页总数、稳定排序、错误 SQL 审查和完整查询仍需证据 |
| 数据一致性 | 能解释主键、唯一约束、事务、原子更新和幂等分别防止什么问题 | 有事务测试经历，但表结构设计、异常传播和重复写入仍需结合场景验证 |
| 小修改 | 能把需求写成输入、输出和边界，在同类实现或 AI 提示下做最小修改，检查 diff 并解释原因 | 已有分页参数保护经历，但不是完全独立闭环；当前不要求从零手写完整模块 |
| 测试与调试 | 能设置断点、观察参数、运行相关测试并区分验证层次；能审查 AI 生成的测试是否覆盖需求 | 已有真实 Debug 和事务测试经历，测试预期和边界设计仍需练习 |
| Docker 与部署检查 | 能看懂端口、数据卷和 Compose 服务，通过状态、日志和健康接口做只读核对 | 有远程部署接触，尚未系统验证镜像、容器、数据卷和网络关系；FinalShell 操作由本人执行 |
| Git 协作 | 能检查 status / diff，排除无关文件和敏感信息；按真实项目流程完成分支、同步、PR 和审查 | 协作流程问答已核对，尚未完成独立远端 PR 闭环；不擅自处理当前笔记仓库的删除和未跟踪状态 |

> 通过标准 不要求所有代码都脱离 AI 从零手写。即使大部分实现可以参考现有代码或由 AI 起草，也必须能说明改了什么、输入输出是什么、怎样验证，并能发现 JOIN 放大、NULL 丢失、日期边界、权限缺失、事务失效和无关 diff 等常见问题。如果仍需要别人给出完整步骤才能判断结果，就继续缩小任务，而不是刷新视频或直接复制更大的模块。实际项目任务到来后，以项目的代码规范、测试和审查要求为准；生产迁移、认证框架、复杂事务和敏感数据方案仍需有经验的人审查。

## 附录 A. 一页速查表

### 声明、输入输出与控制流

```java
// 变量与常量
int count = 0;
long big = 3_000_000_000L;
final int LIMIT = 100;
var text = "local type inference";

// 数组与集合
int[] array = {1, 2, 3};
List<String> list = new ArrayList<>();
Set<String> set = new HashSet<>();
Map<String, Integer> map = new HashMap<>();

// 遍历
for (int n : array) { }
for (var entry : map.entrySet()) { }
list.forEach(System.out::println);

// 输入输出与比较
System.out.println("text");
System.out.printf("%.2f%n", 3.14159);
a.equals(b);
Objects.equals(a, b);
```

### 类、接口与异常

```java
class Person {
    private final String name;
    Person(String name) { this.name = name; }
    String getName() { return name; }
}

record Point(int x, int y) { }

interface Repository<T> {
    Optional<T> findById(String id);
}

try (BufferedReader reader = Files.newBufferedReader(path, UTF_8)) {
    return reader.readLine();
} catch (IOException e) {
    throw new UncheckedIOException("读取失败：" + path, e);
}
```

### 集合、Stream 与 Optional

```java
list.add("A");
list.remove("A");
list.contains("A");
map.put("A", 1);
map.getOrDefault("A", 0);
map.merge("A", 1, Integer::sum);
map.remove("A");

List<String> names = students.stream()
        .filter(s -> s.score() >= 60)
        .sorted(Comparator.comparingInt(Student::score).reversed())
        .map(Student::name)
        .toList();

Student found = service.findById(id)
        .orElseThrow(() -> new IllegalArgumentException("不存在：" + id));
```

### 命令与调试

```bash
java -version
javac -version
javac -encoding UTF-8 Hello.java
java Hello
mvn test
mvn package
```

## 附录 B. 后续方向与可靠资料入口

| 目标 | 下一阶段建议 | 暂时不用急着学 |
| --- | --- | --- |
| 当前项目准备期 | MySQL 查询口径、约束、事务、索引与安全变更；MyBatis；Spring 校验 / 异常 / 事务；分层与模块边界；测试、diff 和改动影响分析 | 微服务、复杂消息队列、生产级分库分表和完整权限框架源码 |
| 真实项目接入 | 按实际仓库和技术栈补环境、规范、数据权限、测试、分支与发布流程，用真实问题替换通用练习 | 在项目未确定前预设必须学习某一套框架或中间件 |
| 岗位 Agent 长期方向 | 模型 API、结构化输出、工具调用、用户内容解析、RAG、岗位数据权限、评测、审计和 Docker 部署 | 同时学习多个 Agent 框架、过早堆叠向量数据库，或在未明确需要时学习模型微调 |
| 前端协作 | 按实际项目或 PlayEdu 现有技术栈读组件、Props、State、Hooks、请求状态和 Network | 为了后端任务同时新开 Vue 或系统学习所有前端工程化 |
| 计算机基础 | 围绕集合、索引、进程线程和系统调用补缺，按需要继续数据结构与操作系统 | 算法竞赛、内核开发和脱离实际问题的术语背诵 |
| 数据库与中间件 | 先把 MySQL 统计口径、约束、事务、索引和 EXPLAIN 用扎实，再按真实项目学 Redis 等 | 没有使用场景时同时安装和学习多款中间件 |

每加入一项新技术，都回答三个问题：它解决当前任务的什么问题？引入了什么成本？怎样测试和验证？不要用课程数量替代可展示、可复现的成果。

### 可靠资料入口

- [Java 17 API](https://docs.oracle.com/en/java/javase/17/docs/api/)：查询标准类库签名与说明
- [Spring Boot Reference](https://docs.spring.io/spring-boot/)：核对当前项目的 Spring Boot 3 配置与用法
- [MyBatis 官方文档](https://mybatis.org/mybatis-3/)：核对 Mapper XML、动态 SQL 和映射
- [MySQL 8.0 Reference Manual](https://dev.mysql.com/doc/refman/8.0/en/)：查询 SQL、事务、索引和 EXPLAIN
- [JUnit 5 User Guide](https://junit.org/junit5/docs/current/user-guide/)：测试断言与测试组织
- [Python 3 官方教程](https://docs.python.org/zh-cn/3/tutorial/)：模块、类、异常、虚拟环境等基础回查
- [pytest 官方文档](https://docs.pytest.org/)：Python 测试与失败场景
- [FastAPI 官方教程](https://fastapi.tiangolo.com/zh/tutorial/)：请求模型、校验、依赖和接口测试

### 最后检查：是否具备项目准备期的读改判基础

- 能定位一个接口的 Controller、Service、Mapper / XML，并说明登录身份和数据权限条件来自哪里。
- 能读懂 SELECT / JOIN / GROUP BY，预测结果行数，检查 NULL、日期、一对多放大、列表与 total 的统计口径；复杂 SQL 可以借助骨架，但关键判断不能交给 AI 代做。
- 能根据明确边界做局部修改，运行相关正常与异常测试，审查自己或 AI 生成的 diff，并说明未覆盖的场景。
- 能从异常类型、Caused by 和项目栈帧定位问题，使用断点观察关键参数和集合。
- 能解释事务、唯一约束、原子更新和幂等分别解决什么问题，不把它们混为一谈。
- 能检查 Git diff、排除无关文件和敏感信息，并按真实项目流程完成分支、同步、PR 和审查。
- 能通过容器状态、日志、端口、数据卷、健康接口和只读数据库查询核对运行环境，而不是只凭“容器启动了”判断成功。

> 阶段完成标志 不是把这本手册从头到尾看完，也不是必须从零独立写出完整系统，而是至少在一个范围明确的真实或仿真任务中完成“定位或预测、修改或修正、验证、解释、审查”的闭环：需求和边界清楚，SQL 或代码结果可复现，diff 能解释，AI 贡献和提示程度如实记录，未覆盖场景也明确写出。实际项目确定后，直接用真实任务检验这些基础；进入 Agent 阶段后，再学习模型调用、用户内容与业务数据接入、工具权限、评测和部署，最终以独立搭出一个可测试、可控制的窄岗位 Agent 为长期目标。
