# 配置文件加载时机和行为

GHCD使用多个配置文件来共同作用配置，其中，大部分配置（包括程序运行时配置，i18n支持，命令行参数等）都使用同一个ksv数据结构支持和存储，所以配置功能是强大且**危险**的，**不要随意使用他人提供的配置文件和命令行参数，尤其是可以更改配置的命令行参数**

## 加载文件行为

关于本地启动时配置文件加载的全部处理都位于`src/model/util.cpp -> util::load_config();`中，他会加载以下的配置文件（加载顺序按照说明顺序）
> 以下路径的描述以类UNIX为主，关于Windows的路径和行为请参照源代码

- i18n支持文件  
  程序会使用`std::locale("").name();`来获取系统的区域设置，然后加载`/etc/ghcd/i18n/<locale>.i18n.ksv`后将其应用到全局设置区

- 系统配置文件，加载`/etc/ghcd/system.ksv`并应用
- 用户配置文件，加载`$xdg_CONFIG_HOME/ghcd/user.ksv`（如果`xdg_CONFIG_HOME`环境变量存在且可用）或者`~/.config/ghcd/user.ksv`
- 区域配置文件，加载与用户配置文件同目录的`place.cds`，据此根据区域状态加载位于`~/.ghcd/place/<place_name>/place.ksv`的区域配置文件

## 加载时机

文件在主程序运行开始，获取到系统区域设置后调用`util::load_config();`来加载默认磁盘配置文件