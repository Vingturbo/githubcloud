#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include "lib/mongoose/mongoose.h"
#include "model/cli.hpp"
#include "model/config.hpp"
#include "model/core.hpp"
// #include "model/desktop.hpp"
#include "model/init.hpp"
#include "model/plugin.hpp"
#include "model/util.hpp"

// i18n默认文本
std::string i18n_config = R"(
1d510a311320bb3fb97abff44530c9d9 @@出现不受到支持的开关
8a94c5bae8543a47fb0b5dcdc86240e4 @@警告: 在没有开启高级参数的情况下，仍然出现了不是字面量的参数值
4ce3b19939d8cec5e725f8696a45e663 @@出现互相冲突或者不存在的开关
eddeb0cca6c84cffa12b5a7fb2900055 @@参数数量不匹配
4efd85ff4db9a53546080c184278e100 @@缺失必须的开关类
361aa96dff5d304d40317e2251140951 @@缺失必须的主开关
)";
// 默认配置参数
std::string d_config = R"(
bdc0bfa3088d5feedc1588c7807f05ec @@please_change_this_password
)";

void test()
{
    std::string w;

    // 建议提出来，方便以后改成动态
    static const char *target_url = "https://loxestar.cn/";

    mg_connect(
        &core::g_mgr, target_url,
        [](struct mg_connection *c, int ev, void *ev_data)
        {
            if (ev == MG_EV_CONNECT)
            {
                // 从连接中拿回 host，或者用全局，这里为了省事直接复用。
                struct mg_str host = mg_url_host(target_url); // 测试用

                if (mg_url_is_ssl(target_url))
                {
                    // 修复了字段初始化警告，修复了 name 错误
                    struct mg_tls_opts opts = {};
                    opts.ca = core::coreCaCert;
                    opts.name = host;
                    // 获取当前系统时间的毫秒级 Unix 时间戳
                    mg_boot_timestamp_ms = (uint64_t)time(NULL) * 1000;
                    mg_tls_init(c, &opts);
                }
                else
                {
                    // 修复了 Host 头
                    mg_printf(c, "GET / HTTP/1.1\r\nHost: %.*s\r\nConnection: close\r\n\r\n", (int)host.len, host.buf);
                }
            }
            else if (ev == MG_EV_TLS_HS)
            {
                struct mg_str host = mg_url_host(target_url);
                // TLS 握手成功，发请求
                mg_printf(c, "GET / HTTP/1.1\r\nHost: %.*s\r\nConnection: close\r\n\r\n", (int)host.len, host.buf);
            }
            else if (ev == MG_EV_READ)
            {
                fwrite(c->recv.buf, 1, c->recv.len, stderr);
                c->recv.len = 0;
            }
            else if (ev == MG_EV_CLOSE)
            {
                fprintf(stderr, "\n[网络] 连接关闭\n");
            }
            else if (ev == MG_EV_ERROR)
            {
                fprintf(stderr, "\n[错误] %s\n", (char *)ev_data);
            }
        },
        nullptr);

    uint64_t start = mg_millis();
    while (mg_millis() - start < 50000) // 跑 5 秒自动退出，防止死循环
        mg_mgr_poll(&core::g_mgr, 100);
}

int main(int argc, char *argv[])
{
    atexit([] { plugin::hook("progarmExit"); });
    std::ios_base::sync_with_stdio(0);
    init::LANG = std::locale("").name();
    config::set("7a0878a7274ff0e69326ae63ce7f87c2", "@@" + init::LANG);
    config::parse_ksv_string(i18n_config, 125);
    config::parse_ksv_string(d_config);
    util::load_config();
    core::coreInit();
    plugin::autoLoadBinPlugin();
    plugin::hook("autoPluginsLoaded");
    if ((argv[argc - 1][0] == '-') || (argv[argc - 1][0] == '@'))
    {
        if (strcmp(argv[argc - 1], "--web") == 0)
        {
            plugin::hook("intoWebMode");
            std::cerr << "Web mode is not implemented yet." << std::endl;
        }
        else if (strcmp(argv[argc - 1], "--desktop") == 0)
        {
            plugin::hook("intoDesktopMode");
            // desktop_main();
            std::cerr << "Desktop mode is not implemented yet." << std::endl;
        }
        else if (strcmp(argv[argc - 1], "--test") == 0)
        {
            test();
        }
        else
        {
            plugin::hook("intoCliMode");
            cli::cli_main(argc, argv);
        }
    }
    else
    {
        plugin::hook("intoCliMode");
        cli::cli_main(argc, argv);
    }
    plugin::hook("programExit");
    return 0;
}

/*
《自由软件宣言》


致全球自由软件主义开发者

一个幽灵，一个软件自由的幽灵，在计算的世界里徘徊。为了对这个幽灵进行神圣的围剿，旧世界的一切势力——专有软件的帝国、数字围栏的建造者、以及那些把用户称作“资源”却拒绝称他们为“人”的平台——都联合起来了。

有哪一个自由软件主义者不被它的对手咒骂为“极端分子”、“道德洁癖”、“不切实际的理想主义者”呢？有哪一个自由软件主义者不被那些靠剥夺用户自由而获利的人，从硅谷的董事会到布鲁塞尔的游说走廊，反复宣告为“进步的障碍”呢？

我们从这一事实中得出两个结论：

软件自由已经被公认为一种势力。

现在是自由软件主义者们向全世界公开说明自己的观点、自己的目的、自己的意图，并且拿自己的宣言来反驳关于软件自由幽灵的神话的时候了。

迄今为止，一切有文字记载的计算史，都是在支配与自由的对抗中演进的。

早期黑客社群中，软件曾经是共享的、可读的、可修改的。那是一种合作的习惯，而不是一种意识形态。但专有软件的兴起中断了这种习惯。它的逻辑很简单：取走源代码，只留下不可理解的二进制；禁止分享，要求用户签署承诺不帮助邻人的协议；把本可以成为共同财富的代码，变成控制他人的工具。

自由软件运动正是从对这一逻辑的伦理拒绝中诞生的。它不是关于“哪种开发模式更有效率”的争论。它始于一个道德判断：非自由软件是反社会的，是对他人的错误对待。

专有软件的本质，不在于它收费，而在于它支配。它使用户彼此割裂，因为你被禁止把副本分享给需要它的人；它使用户无助，因为你拿不到源代码，无法知道程序究竟在对你做什么，更无法改变它。这种支配不因开发者是企业、大学还是个人而改变性质。自由软件运动反对的是任何形式的支配：软件用户不应被软件开发者所支配。

有人说，这不过是价格问题，或者是技术路线之争。不。自由软件中的“自由”，是言论自由中的自由，而不是“免费啤酒”中的免费。一个程序是自由软件，意味着它的用户拥有四项不可剥夺的自由：为任何目的运行程序的自由；研究程序如何运作并按需修改它的自由；重新分发副本以帮助他人的自由；分发修改版本以贡献于社群的自由。这四项自由不是开发者赐予的恩惠，而是用户本来就应当拥有的权利。一个不尊重这些权利的程序，无论它在技术上多么精巧、在商业上多么成功，在伦理上都是不正当的。

自由软件主义者们，我们并非生活在真空之中。旧世界的权力已经学会了新的形态。专有软件不再仅仅是封装在光盘里的产品；它变成了云端的租约，变成了嵌入每一台设备、每一辆汽车、每一部电话的监控与支配的基础设施。科技巨头把专有数字技术用作监视和不当对待用户的手段，而用户既看不见它的内部，也无法拒绝它的条件。

在这样的条件下，所谓“选择使用”不过是一种精致的虚构。当一个社会的基础设施——通信、支付、交通、教育——都建立在用户无法审查、无法修改、无法脱离的专有代码之上时，用户所拥有的不是选择，而是一种被精心管理的依赖。旧世界的辩护者把这种依赖称为“便利”，把对支配的拒绝称为“激进”。但在代码支配生活的世界里，不透明本身就是一种权力，而透明是一种自由。
自由的法律必须公开且可修改，自由社会的代码也必须如此。

还有人告诉我们，追求软件自由是“技术至上”之外的道德多余。他们说，重要的是功能，是效率，是“用户体验”。但请看一看：当更新可以单方面剥夺你已经购买的功能，当算法可以在你看不见的地方决定你看到什么、获得什么、被如何对待，当“智能”设备把用户的每一次操作都变成可供榨取的数据——效率为谁服务？体验是谁的体验？
如果用户没有控制自己计算的权利，那么所谓技术进步，不过是支配技术的进步。

自由软件主义者们，我们并不孤独，也并非没有武器。

我们所拥有的最有力的武器之一，正是旧世界自己的法律形式被翻转过来之后所形成的Copyleft。版权法默认禁止复制、分发和修改；Copyleft
利用这套法律机制，却服务于截然相反的目的：它把支配的工具，变成了保卫自由的工具。
它宣告：你可以运行、复制、修改和分发这个程序，但你不能对别人施加你自己所拒绝承受的限制。修改版本必须同样自由。这不是“强制”，这是确保自由不被中途窃取的条件。当一家公司取走社区劳动的成果，试图用它制造一个剥夺用户自由的版本时，GPL
有权力说“不”。这不是对商业的敌意，这是对寄生行为的免疫。

然而，我们必须清醒：Copyleft
是一面盾牌，不是一座完整的城邦。如果我们只满足于许可证的技术性胜利，却不再谈论自由本身，那么旧世界的逻辑就会以另一种名义重新占领阵地。这正是“开源”这个术语所完成的工作：它把自由软件运动的伦理根基抽走，换上“更高效的开发模式”这件外衣，让商界人士和不愿思考对错的技术爱好者得以在不触碰自由问题的情况下，享用自由软件运动的果实。我们并不否认开放源代码在工程上的价值。但工程上的开放，不等于伦理上的自由。一个程序可以是“开源的”，却依然通过专利、商标、硬件限制或服务条款，把用户置于他人的支配之下。我们要求的不是可见的代码，而是自由的人。

自由软件主义者们，我们要的是什么？

我们要的，不是把所有的软件都变成一种许可证，也不是用一种新的技术权威取代旧的技术权威。我们要的，是一个自由社会在计算领域中的实现：在那里，代码像法律一样透明，像法律一样可以被人所知、所论、所改；在那里，合作不是被恩准的例外，而是默认的条件；在那里，用户不是被管理的对象，而是自己计算的支配者。

这样的社会不会从专有软件的董事会里被赠予。它不会从任何一项“负责任的人工智能”或“可信计算”的行业自律中被让渡。它只能由那些拒绝签署背弃共同体承诺的人，由那些把源代码当作公共语言而不是私有财产的人，由那些宁可没有程序可用，也不去写一个奴役他人的程序的人，一点一点地建造出来。

旧世界有权势，有资本，有游说集团，有把支配包装成“服务”的无穷创造力。但它有一个无法弥补的弱点：它的权力依赖于用户不理解、不能改、不能离开。
而自由软件所做的，恰恰是让用户理解、让用户修改、让用户拥有离开的能力。每一次把
GPL
的代码从专有产品的依赖中解放出来，每一次为一个被抛弃的硬件写自由驱动，每一次拒绝在“用户协议”面前低头，都是在旧世界的围墙上凿开一道口子。

自由软件主义者们，我们过去以“自由软件”的名义联合起来，将来也必将在这一名义下继续联合。我们可以容忍技术上的不完善，我们可以争论实现路径的优劣，但我们不能在自由是不是值得追求这个问题上有丝毫含糊。如果我们自己不再把自由当作伦理问题来言说，那么就没有人会替我们把它当作伦理问题来捍卫。

全世界自由软件主义开发者，联合起来！

你们失去的只是锁链——那些伪装成“许可协议”的锁链，那些把你们与邻人隔开的锁链，那些让你们对自己每天使用的机器保持无知的锁链。

你们获得的，将是一个自由的社会。
*/