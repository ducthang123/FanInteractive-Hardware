#include "I2Cdev.h"
#include "MPU6050.h"
#include "Wire.h"

// ====== KHAI BÁO BIẾN CẢM BIẾN ======
MPU6050 mpu;
int16_t ax, ay, az;
int16_t gx, gy, gz;

// ====== CẤU HÌNH THUẬT TOÁN (Giao diện "Expert") ======
const float DECAY_RATE = 0.97;    // Tốc độ gió tan (0.90: tan nhanh, 0.99: tan rất chậm)
const float SENSITIVITY = 0.8;    // Độ nhạy cú vẫy (Càng cao càng dễ đạt max gió)
const float MIN_THRESHOLD = 8.0;  // Lọc nhiễu tĩnh (tránh gió tự nhảy khi để yên)
const int   BAUD_RATE = 115200;   // Tốc độ Serial (nên để cao để mượt)

// ====== BIẾN TRẠNG THÁI ======
float currentWind = 0;
float finalOutput = 0;

void setup() {
  // Khởi tạo Serial và I2C
  Serial.begin(BAUD_RATE);
  Wire.begin();

  // Khởi tạo MPU6050
  // Serial.println("Dang ket noi MPU6050...");
  mpu.initialize();

  // Kiểm tra kết nối
  if (!mpu.testConnection()) {
    // Serial.println("MPU6050 ket noi that bai!");
    while (1); 
  }
}

void loop() {
  // 1. Đọc dữ liệu thô từ cảm biến
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  // 2. Xử lý vận tốc góc (Gyro) của trục chính (giả định là trục X)
  // Chia cho 131.0 để chuyển sang độ/giây (với range +/- 250)
  float gyroRate = abs(gx / 131.0);

  // 3. Noise Gate: Loại bỏ rung động nhỏ không mong muốn
  if (gyroRate < MIN_THRESHOLD) {
    gyroRate = 0;
  }

  // 4. Thuật toán Peak & Decay (Tạo linh hồn cho quạt)
  float force = gyroRate * SENSITIVITY;
  
  if (force > currentWind) {
    // Nếu vẫy mạnh hơn mức hiện tại -> Cập nhật đỉnh mới ngay lập tức (Instant response)
    currentWind = force;
  } else {
    // Nếu không vẫy hoặc vẫy nhẹ -> Gió giảm dần (Vật lý học)
    currentWind *= DECAY_RATE;
  }

  // 5. Chuẩn hóa dữ liệu về khoảng 0.0 - 1.0
  // 200 là ngưỡng vận tốc vẫy tay mạnh (có thể điều chỉnh tùy ý)
  finalOutput = currentWind / 200.0;
  finalOutput = constrain(finalOutput, 0.0, 1.0);

  // 6. Exponential Curve (Game Feel)
  // Bình phương giá trị giúp gió nhẹ thì rất êm, vẫy mạnh thì hiệu ứng bùng nổ
  finalOutput = finalOutput * finalOutput;

  // 7. Gửi dữ liệu ra Serial Plotter hoặc phần mềm (Unity/TouchDesigner)
  // Tôi in ra cả thanh bar để bạn dễ debug trên Serial Monitor
  sendToOutput(finalOutput);

  // Delay nhỏ để ổn định tốc độ lấy mẫu (Sample rate ~100Hz)
  delay(10);
}

// Hàm hỗ trợ in dữ liệu đẹp mắt
void sendToOutput(float val) {
  // In số để vẽ biểu đồ (Serial Plotter)
  Serial.print("Wind_Power:");
  Serial.print(val);
  Serial.print(","); 

  // In thanh bar mô phỏng (Serial Monitor)
  Serial.print(" [");
  int barWidth = val * 20;
  for (int i = 0; i < 20; i++) {
    if (i < barWidth) Serial.print("=");
    else Serial.print(" ");
  }
  Serial.println("]");
}
