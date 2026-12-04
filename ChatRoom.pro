TEMPLATE = subdirs
CONFIG  += ordered

SUBDIRS = common server client

# 演示/截图脚本单独作为一个子项目，源码在 tools/ 下
SUBDIRS += shotsapp
shotsapp.subdir   = tools
shotsapp.file     = $$PWD/tools/shots.pro
shotsapp.depends  = common

server.depends = common
client.depends = common

OTHER_FILES += README.md