# TinyTicket

A multi-platform ticket buyer with ESP32S3 and touch simulator with C++ written by FriendshipEnder.

----

# 当前进度: 第二次硬件技术测试

- 本次测试了串口输出, oled屏幕, 板载boot按钮和板载灯, 但仅仅运行测试的话, 该版本不需要OLED屏幕也可以工作.

- 所需材料: ESP32S3 N16R8开发板一个

- 可选择的材料:　面包板，　杜邦线, OLED12864屏幕 (tb购物车链接 : 88£UJPZUiuBUVo₤ https://m.tb.cn/h.7IXhmbi HU006 快来看我购物车里的好宝贝~)

- 烧录成功之后, 屏幕会亮白灯, 短按板子上的boot按钮后变为红色, 长按则变为蓝色, 双击变为绿色.

- 如果带oled屏幕, 屏幕接线为 gnd--gnd, vcc--3v3, scl--io5, sda--io4. 烧录成功屏幕会滚动显示图片 "十字王朝 万物奏造".

- 如果上述操作成功, 请在群里吱一声。

- release中, 提供了安装包, 烧录程序和串口监视程序sscom.

- 该版本成功之后, 将会正式开始开发网络相关内容 (ipv6, ...)

## 反馈到群里 qq群号: 1074208276 标注来源是github 别的我不想写了