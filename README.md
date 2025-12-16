#  Webserver quản lý việc mở khóa cửa trên ESP32
Project cho ESP32-S3 dùng để quản lý việc đóng mở cửa bằng cách đăng nhập tài khoản được cung cấp bởi quản trị viên.

## Overview
Project này dùng để quản lý việc đóng/mở cửa thông qua web server, người dùng chỉ cần đăng nhập bằng tài khoản được cung cấp là có thể mở được cửa thông qua giao diện đồ họa.

Lưu ý: project này mới chỉ được thử nghiệm trên dòng vi điều khiển ESP32-S3, không đảm bảo sẽ hoạt động bình thường trên các dòng vi điều khiển khác. Tùy vào các biến thể board/chip khác nhau mà có thể lựa chọn giữa cấu hình 8MB và 16MB flash, lựa chọn bật/tắt 2 build flags tùy thuộc vào board có chip UART bridge hay không.

## Tính năng
- Đăng nhập bằng tài khoản
- Thực hiện mở/khóa cửa trên giao diện web
- Thêm chức năng quản lý người dùng cho admin

## Yêu cầu phần mềm/phần cứng
- Viusal Studio Code cùng extension PlatformIO IDE
- Board ESP32-S3 để đảm bảo ổn định (có thể lựa chọn devkit hoặc các board custom khác)
- Driver USB Serial tùy vào chip nạp

## Cài đặt
- Tải project 
```
git clone git@github.com:VanMinhCS/ESP32_DoorControl_Webserver.git
cd ESP32_DoorControl_Webserver
code .
```
- Kết nối ESP32 với laptop qua dây cáp 
- Mở extension PlatformIO IDE, mở PROJECT TASK -> esp32-s3-devkitc-1 -> Platform -> Build Filesystem Image -> Upload Filesystem Image
<p align="center">
  <img src="image/Filesystem.png" width="500"/>
</p>

- Sau khi tải xong filesystem, tiếp tục ở PROJECT TASK -> esp32-s3-devkitc-1 -> General -> Build -> Upload -> Monitor
<p align = "center">
  <img src = "image/Build.png" width="500"/>
</p>

## Sử dụng
- Sau khi code được nạp thành công, thực hiện kết nối vào Wifi "ESP32 Door Control Webserver", mật khẩu mặc định là 12345678
<p align = "center">
  <img src = "image/Wifi.png" width="500"/>
</p>

- Mở trình duyệt bất kì và kết nối vào địa chỉ 192.168.4.1, màn hình đăng nhập sẽ hiện ra
<p align = "center">
  <img src = "image/Login.png" width="500"/>
</p>

- Cấu hình mặc định của Project đã có sẵn 1 normal user (username: User1, password: 123) và 1 admin user (username: Admin1, password: 123)
    - Normal user: sẽ chỉ có giao diện điều khiển cửa cơ bản
    <p align = "center">
        <img src = "image/User.png" width="500"/>
    </p>

    - Admin user: Ngoài giao diện điều khiển cửa còn có thêm chức năng quản lý người dùng
    <p align = "center">
        <img src = "image/Admin1.png" width="500"/>
    </p>
    Ở đây, quản trị viên có thể xem danh sách user hiện tại, thực hiện thêm/xóa bớt user, chỉnh sửa user hàng loạt với tính năng nhập/xuất danh sách user dưới dạng JSON
    <p align = "center">
        <img src = "image/Admin2.png" width="500"/>
        <img src = "image/Admin3.png" width="500"/>
    </p>

    Mẹo: có thể tạo nhanh danh sách bằng web [tại đây](https://tableconvert.com/json-generator), thêm các cột username, password, role như chỉnh sửa Excel, nhập Root Object Name ở dưới là users sau đó copy đoạn JSON.

## Tùy chỉnh
Ngoài những dữ liệu đã được thiết lập sẵn, người dùng hoàn toàn có thể thay đổi một số dữ liệu như tên Wifi, mật khẩu Wifi tại include/config.h, thiết lập về bộ nhớ Flash cho phù hợp với board, dựa trên việc board có UART bridge hay không để bật 2 build flags trong file platformio.ini