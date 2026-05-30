#include <Wire.h>
#include <Adafruit_LiquidCrystal.h>

// --- DEFINIÇÕES DE HARDWARE ---
const uint8_t PINO_LDR = A0;
const uint8_t PINO_TEMP = A1;
const uint8_t PINO_VIBRACAO = 2; 

const uint8_t PINO_LED_AMARELO = 3;
const uint8_t PINO_LED_VERMELHO = 4;
const uint8_t PINO_BUZZER = 5;
const uint8_t PINO_LED_VERDE = 6;

// --- CONFIGURAÇÕES DE REGRAS DE NEGÓCIO ---
const float TEMP_CRITICA_MIN = 0.0;   // Abaixo disso é estado crítico
const float TEMP_MINIMA = 15.0;       // Faixa ideal começa aqui
const float TEMP_MAXIMA = 35.0;       // Faixa ideal termina aqui
const float TEMP_CRITICA_MAX = 60.0;  // Acima disso é estado crítico
const int LUM_MINIMA = 20;

// Inicializa o LCD I2C no endereço padrão do Tinkercad (0)
Adafruit_LiquidCrystal lcd(0);

// --- ESTADOS GLOBAIS ---
const uint8_t ESTADO_NOMINAL = 0;
const uint8_t ESTADO_ALERTA_AMARELO = 1;
const uint8_t ESTADO_ALERTA_VERMELHO = 2;

// ====================================================================
// 1. CLASSE SENSOR MANAGER
// ====================================================================
class SensorManager {
  private:
    float temperatura;
    int luminosidade; 
    bool impactoDetectado;

  public:
    void init() {
      pinMode(PINO_LDR, INPUT);
      pinMode(PINO_TEMP, INPUT);
      pinMode(PINO_VIBRACAO, INPUT_PULLUP);
      temperatura = 0.0;
      luminosidade = 0;
      impactoDetectado = false;
    }

    void atualizar() {
      // Luminosidade
      int valorLDR = analogRead(PINO_LDR);
      luminosidade = map(valorLDR, 0, 1023, 0, 100); 

      // Temperatura
      int valorTemp = analogRead(PINO_TEMP);
      float voltagem = valorTemp * (5.0 / 1023.0);
      temperatura = (voltagem - 0.5) * 100.0;

      // Impacto
      impactoDetectado = (digitalRead(PINO_VIBRACAO) == LOW);
    }

    float getTemperatura() const { return temperatura; }
    int getLuminosidade() const { return luminosidade; }
    bool getImpacto() const { return impactoDetectado; }
};

// ====================================================================
// 2. CLASSE ALERT MANAGER
// ====================================================================
class AlertManager {
  private:
    uint8_t estadoAtual;
    unsigned long tempoAnteriorBlink;
    bool estadoLedBuzzer;

  public:
    void init() {
      pinMode(PINO_LED_VERDE, OUTPUT);
      pinMode(PINO_LED_AMARELO, OUTPUT);
      pinMode(PINO_LED_VERMELHO, OUTPUT);
      pinMode(PINO_BUZZER, OUTPUT);
      estadoAtual = ESTADO_NOMINAL;
      tempoAnteriorBlink = 0;
      estadoLedBuzzer = false;
    }

    // Recebe os dados via parâmetro (Injeção/Desacoplamento)
    void atualizar(float temp, int lum, bool impacto) {

      // A. AVALIAÇÃO DE ESTADO
      // 1. Condições Críticas (Vermelho): Impacto OU Temperaturas Extremas
      if (impacto || temp >= TEMP_CRITICA_MAX || temp <= TEMP_CRITICA_MIN) {
        estadoAtual = ESTADO_ALERTA_VERMELHO;
      } 
      // 2. Condições de Atenção (Amarelo): Fora do ideal, mas sem atingir o crítico
      else if (temp < TEMP_MINIMA || temp > TEMP_MAXIMA || lum < LUM_MINIMA) {
        estadoAtual = ESTADO_ALERTA_AMARELO;
      } 
      // 3. Tudo OK (Verde)
      else {
        estadoAtual = ESTADO_NOMINAL;
      }

      // B. ACIONAMENTO DE ATUADORES
      switch (estadoAtual) {
        case ESTADO_NOMINAL:
          digitalWrite(PINO_LED_VERDE, HIGH);
          digitalWrite(PINO_LED_AMARELO, LOW);
          digitalWrite(PINO_LED_VERMELHO, LOW);
          noTone(PINO_BUZZER);
          break;
          
        case ESTADO_ALERTA_AMARELO:
          digitalWrite(PINO_LED_VERDE, LOW);
          digitalWrite(PINO_LED_AMARELO, HIGH);
          digitalWrite(PINO_LED_VERMELHO, LOW);
          noTone(PINO_BUZZER);
          break;
          
        case ESTADO_ALERTA_VERMELHO:
          digitalWrite(PINO_LED_VERDE, LOW);
          digitalWrite(PINO_LED_AMARELO, LOW);
          
          // Blink não bloqueante robusto (250ms)
          if (millis() - tempoAnteriorBlink >= 250) {
            tempoAnteriorBlink = millis();
            estadoLedBuzzer = !estadoLedBuzzer; // Alterna o estado
            
            if (estadoLedBuzzer) {
              digitalWrite(PINO_LED_VERMELHO, HIGH);
              tone(PINO_BUZZER, 1000);
            } else {
              digitalWrite(PINO_LED_VERMELHO, LOW);
              noTone(PINO_BUZZER);
            }
          }
          break;
      }
    }

    uint8_t getEstado() const { return estadoAtual; } 
};

// ====================================================================
// 3. CLASSE DISPLAY MANAGER
// ====================================================================
class DisplayManager {
  private:
    unsigned long tempoAnterior;
    const unsigned long intervaloUpdate = 300; 

  public:
    void init() {
      lcd.begin(16, 2);
      lcd.setBacklight(1);
      lcd.clear();
      lcd.setCursor(0, 0);
      // F() salva a string na memória Flash, otimizando a RAM
      lcd.print(F("SISTEMA INICIADO"));
      delay(1000);
      tempoAnterior = 0;
    }

    // Recebe todos os dados necessários via parâmetro
    void atualizar(uint8_t estado, float temp, int lum, bool impacto) {
      if (millis() - tempoAnterior >= intervaloUpdate) {
        tempoAnterior = millis();
        lcd.clear();

        // LINHA 0
        lcd.setCursor(0, 0);
        if (estado == ESTADO_NOMINAL) lcd.print(F("ST:OK  T:"));
        else if (estado == ESTADO_ALERTA_AMARELO) lcd.print(F("ST:ATN T:"));
        else lcd.print(F("ST:CRT T:"));
        
        lcd.print((int)temp);
        lcd.print("C");

        // LINHA 1
        lcd.setCursor(0, 1);
        lcd.print(F("L:"));
        lcd.print(lum);
        lcd.print(F("% "));
        
        if (impacto) lcd.print(F("V:ALERTA"));
        else lcd.print(F("V:ESTAVL"));
      }
    }
};

// Instâncias
SensorManager sensorManager;
AlertManager alertManager;
DisplayManager displayManager;

// ====================================================================
// LOOP PRINCIPAL
// ====================================================================
void setup() {
  Serial.begin(115200);
  sensorManager.init();
  alertManager.init();
  displayManager.init();
}

void loop() {
  // 1. Coleta de dados
  sensorManager.atualizar();
  
  // 2. Processamento da lógica de negócios com injeção de dependência
  alertManager.atualizar(
    sensorManager.getTemperatura(), 
    sensorManager.getLuminosidade(), 
    sensorManager.getImpacto()
  );
  
  // 3. Atualização de interface
  displayManager.atualizar(
    alertManager.getEstado(),
    sensorManager.getTemperatura(),
    sensorManager.getLuminosidade(),
    sensorManager.getImpacto()
  );
}
