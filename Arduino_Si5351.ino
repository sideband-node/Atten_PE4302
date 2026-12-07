/*

 Пример подключение энкодера к ssd1306 
 Это рабочая версия прошивки для управления синтезатором 
 частота 7МГц на экране отображается адекватно все цифры  

  */


#include <GyverOLED.h>
#include <EncButton.h>      // библиотека кнопок
#include "si5351.h"
#include "Wire.h"

Si5351 si5351;             // 

//Si5351 si5351(0x60);     //Si5351 I2C Address 0x60 (адрес I2C для Si5351)

GyverOLED<SSH1106_128x64> oled;  // address SSD1306 задан в библиотеке 0х3С 

#define T_AMOUNT 7        // количество задач главный цикл
#define XT_CAL_F 33000    //
#define IF 455            // введите вашу IF (промежуточную) частоту, ex: 455 = 455kHz,

const int Led_Blue = 13;   // Зеленый  Led_Blue  (Выход)
const int amplifier = 4;   // Драйвер усилителя (коммутирует минус поэтому не заработал нужно реле )
// Пины энкодера
const int pinCLK = 2;       // меандр А
const int pinDT = 3;        // меандр В
//const int pinSW = A1;       // 
Button pinSW = A1;          //кнопка Push "в ручке"
//const int pinBack = A0;     // 
Button pinBack = A0;         // кнопка Back на плате
const int pinConfirm = A2;  // кнопка Confirm на плате


bool Mig_led = false;                // флаг светодиода-зеленого
bool flag_plus_minus = false;        // флаг +/- 10 ед. при нажатии кнопки в ручке
bool flag_polarnost = false;         // флаг полярность зависит от того в какую стор. крутится энкодер
long cal = XT_CAL_F;                 // si5351 registr
unsigned long freq, freqold, fstep;  // регистры для изменения частоты
unsigned long time_now = 0;           //  сюда зачем то копируется = millis 
byte count, x, xo;                    //

long interfreq = IF, interfreqold = 0;  //


uint32_t tmrSwitch;  // таймер главного цикла
byte task;           // номер текущей задачи


int counter = 2;  // регистр энкодера
int currentStateCLK;
int lastStateCLK;



void task1() {  // управление si5351
  Serial.println("Task_1");   
  
 
    freq = 7000000;   // начальная частота 7МГц
    interfreq = counter;

     si5351.set_freq((freq + (interfreq * 1000ULL)) * 100ULL, SI5351_CLK1);  //  

  // si5351.set_freq(707400000ULL, SI5351_CLK1); //отправка команды на установку частоты
  // si5351.update_status();
}

void task2() {  // опрос Push_baton +/- по 10ед.
  Serial.println("Task_2");
  if (flag_plus_minus == true) {
    if (flag_polarnost == true) {
      counter = counter + 100;
    } else {
      counter = counter - 100;
    }
    flag_plus_minus = false; // сбрасываем флаг нажатия кнопки 
  } 
}

void task3() {  // опрос  
  Serial.println("Task_3"); 
  
}

void task4() {  // опрос 
  Serial.println("Task_4");
  
}

void task5() {  // вывод на SSD1306
  Serial.print("Task_5");

  // Вывод на дисплей
  oled.clear();
  oled.setCursor(2, 1);     // курсор в (пиксель X, строка Y)
  oled.setScale(2);         // это размер шрифта
  oled.print("Частота: ");  //  
  oled.setCursor(12, 4);    // устанавливаем курсор в правую сторону
  oled.autoPrintln(true);   // автоматически переносить текст
  oled.print(  freq + (interfreq));      // счетчик импульсов энкодера (  freq + (interfreq))
  oled.update();

  Serial.println(counter);
}

void task6() {  // отправка данных на si5351
  Serial.println("Task_6");
}

void task7() {  // пустой цикл "запас чтобы был"
  Serial.println("Task_7");
}


// массив функций, передаём имена функций задач
void (*func[])() = { task1, task2, task3, task4, task5, task6, task7 };



void setup() {

  Serial.begin(115200);
  pinMode(pinCLK, INPUT);             // A encoder
  pinMode(pinDT, INPUT);              // B encoder
                                      // pinMode(pinSW, INPUT_PULLUP);       // кнопка Push
                                      // pinMode(pinBack, INPUT_PULLUP);     // кнопка
  pinMode(pinConfirm, INPUT_PULLUP);  // кнопка

  pinMode(Led_Blue, OUTPUT);  // зел.светодиод Live_Signal работает главный таймер
  pinMode(amplifier,OUTPUT);          // тут усилитель вкл/выкл  

  oled.init();  // инициализация

  si5351.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0);
  si5351.set_correction(cal, SI5351_PLL_INPUT_XO);
  si5351.drive_strength(SI5351_CLK1, SI5351_DRIVE_8MA);
  si5351.output_enable(SI5351_CLK0, 0);  //1 - Enable / 0 - Disable CLK
  si5351.output_enable(SI5351_CLK1, 1);
}


void loop() {

  pinSW.tick();  // опрос кнопки в ручке энкодера
  if (pinSW.click()) flag_plus_minus = true; // если кнопка нажата уст.флаг 

  pinBack.tick();  // 
  if (pinBack.click()) digitalWrite(amplifier,!digitalRead(amplifier)); // вкл/выкл усилитель 
 

  if (millis() - tmrSwitch >= 50) {  // *** таймер главного цикла !!! ***
    tmrSwitch = millis();
    if (++task >= T_AMOUNT) task = 0;  // переключаем по кругу
    func[task]();                      // вызов текущей функции-задачи

    Mig_led = !Mig_led;  //  Светодиод зеленый на плате "Мигает"

    if (Mig_led) {
      digitalWrite(Led_Blue, HIGH);  // включил
    } else {
      digitalWrite(Led_Blue, LOW);  // выключил
    }
  }
  // Чтение энкодера
  currentStateCLK = digitalRead(pinCLK);

  if (currentStateCLK != lastStateCLK && currentStateCLK == 1) {
    if (digitalRead(pinDT) != currentStateCLK) {
      counter = counter + 10;
      flag_polarnost = true;  // прибавляем значение если нажата кнопка
    } else {
      counter = counter - 10;
      flag_polarnost = false;  // вычитаем если нажата кнопка в кучке
    }
  }
  lastStateCLK = currentStateCLK;
}
