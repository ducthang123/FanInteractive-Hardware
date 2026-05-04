#include "I2Cdev.h"
#include "MPU6050.h"
#include "Wire.h"

MPU6050 mpu;

// ====== CẤU HÌNH (Dễ dàng tinh chỉnh) ======
float DECAY_RATE = 0.98;      // Tốc độ tan gió (Càng gần 1.0 tan càng chậm)
float ACCUMULATION = 0.3;     // Mỗi cú vẫy bồi thêm bao nhiêu (Tăng nếu muốn quạt nhanh thì gió mạnh)
float SENSITIVITY = 0.6;      // Độ nhạy biên độ (Quạt mạnh 1 phát lên luôn)
float NOISE_GATE = 15.0;      // Ngưỡng lọc nhiễu (Dưới ngưỡng này coi như đứng yên)
float MAX_VALUE = 200.0;      // Ngưỡng để đạt 100% gió

// ====== BIẾN TRẠNG THÁI ======
float currentWind = 0;
bool isSwinging = false;

void setup() {
    Serial.begin(115200);
    Wire.begin();
    mpu.initialize();
    if (!mpu.testConnection()) {
        while (1); // Dừng nếu không thấy cảm biến
    }
}

void loop() {
    int16_t gx, gy, gz;
    mpu.getRotation(&gx, &gy, &gz);

    // 1. Chuyển đổi về độ/giây và lấy Trị tuyệt đối (Quan trọng!)
    // Vẫy trái hay phải, tới hay lui đều lấy số dương để so sánh
    float gyroRate = abs(gx / 131.0);

    // 2. Lọc nhiễu
    if (gyroRate < NOISE_GATE) gyroRate = 0;

    // 3. Xử lý BIÊN ĐỘ (Quạt mạnh 1 phát)
    float force = gyroRate * SENSITIVITY;
    if (force > currentWind) {
        currentWind = force; 
    }

    // 4. Xử lý TỐC ĐỘ (Quạt nhanh, liên tục)
    // Dùng cơ chế Edge Detection để mỗi cú vẫy chỉ cộng dồn 1 lần
    if (gyroRate > NOISE_GATE * 2) { // Chỉ tính khi vẫy đủ rõ ràng
        if (!isSwinging) {
            currentWind += (gyroRate * ACCUMULATION); // Cộng dồn lực vào mức gió hiện tại
            isSwinging = true;
        }
    } else {
        isSwinging = false;
    }

    // 5. CASE 4: DECAY (Tan biến theo thời gian)
    // Luôn chạy để gió giảm từ từ như thực tế
    currentWind *= DECAY_RATE;

    // Giới hạn currentWind không vượt quá ngưỡng Max để tránh bị tràn số
    if (currentWind > MAX_VALUE) currentWind = MAX_VALUE;

    // 6. CHUẨN HÓA ĐẦU RA (0.0 - 1.0)
    float output = currentWind / MAX_VALUE;
    output = constrain(output, 0.0, 1.0);
    
    // Áp dụng Curve x^2 để cảm giác gió "mượt" hơn
    float finalWind = output * output;

    // 7. DEBUG (Mở Serial Plotter để xem)
    Serial.print("Raw_Gyro:"); Serial.print(gyroRate);
    Serial.print(",");
    Serial.print("Wind_Power:"); Serial.println(finalWind * 100); // Nhân 100 để dễ nhìn trên biểu đồ

    delay(10); // Sampling rate ~100Hz
}
