# Relatório Técnico: Sistema IoT para Monitoramento de Cápsula Espacial

Global Solution 2026 - 1° Semestre | Desafio FIAP: Indústria Espacial 

---

## 1. Introdução

A exploração espacial contemporânea e a nova corrida espacial exigem sistemas altamente confiáveis, uma vez que a segurança dos astronautas e a integridade das missões dependem diretamente de softwares robustos. Em ambientes extremos, fatores como variações anômalas de temperatura, falhas estruturais causadas por impactos e alterações operacionais repentinas precisam ser monitorados continuamente para evitar riscos críticos.

Nesse contexto, a Internet das Coisas (IoT) atua como uma camada essencial de telemetria, permitindo a coleta e o processamento de dados em tempo real na borda (Edge Computing). Inspirado pela complexidade dos softwares de voo aeroespaciais, este projeto apresenta uma solução embarcada que não apenas lê sensores, mas atua como um sistema autônomo de contingência para monitorar as condições de sobrevivência dentro de uma cápsula espacial simulada.

## 2. Objetivo do Projeto

O objetivo principal é desenvolver um Sistema IoT capaz de coletar, processar e exibir informações em tempo real sobre variáveis físicas essenciais para a operação segura de um módulo espacial.

Para garantir a confiabilidade da operação, o sistema implementa uma **Máquina de Estados Finitos (FSM)** baseada em arquitetura de software não-bloqueante, classificando as condições da cápsula em três níveis operacionais: Nominal (Seguro), Alerta Amarelo (Atenção) e Alerta Vermelho (Crítico). O sistema monitora ativamente as seguintes grandezas:

* **Temperatura:** Ambiente interno da cápsula.


* **Luminosidade:** Simulando condições internas (ex: apagões ou falhas no suporte de vida).


* **Vibração:** Indicando possíveis impactos de detritos espaciais ou falhas mecânicas severas.



## 3. Componentes Utilizados

A montagem do hardware foi elaborada de forma a representar os sistemas de telemetria da cápsula utilizando componentes acessíveis e simuláveis.

| Componente | Função no Sistema | Pino Conectado (Arduino) |
| --- | --- | --- |
| **Placa Microcontroladora** | Arduino Uno R3 (Unidade de Processamento) | N/A |
| **Sensor de Temperatura** | TMP36 (Monitoramento térmico interno) | `A1` (Analógico) |
| **Fotorresistor (LDR)** | Sensor de Luminosidade (Monitoramento de apagões) | `A0` (Analógico) |
| **Sensor de Vibração** | Pushbutton/Tilt simulando Inclinômetro (Detecção de impacto) | `2` (Digital) |
| **Display LCD 16x2** | Interface I2C para exibição de telemetria em tempo real | `SDA` / `SCL` |
| **LED Verde** | Indicador Visual: Estado Nominal | `6` (Digital / PWM) |
| **LED Amarelo** | Indicador Visual: Estado de Alerta/Atenção | `3` (Digital / PWM) |
| **LED Vermelho** | Indicador Visual: Estado Crítico | `4` (Digital) |
| **Buzzer** | Alarme Sonoro para alertas críticos | `5` (Digital / PWM) |

## 4. Desenvolvimento do Circuito e Arquitetura

O sistema foi concebido sob um paradigma de Programação Orientada a Objetos (OOP) em C++, dividindo responsabilidades em instâncias especializadas (`SensorManager`, `AlertManager`, `DisplayManager`), eliminando o uso da função `delay()`. Essa abordagem cria um loop **não-bloqueante**, permitindo que a varredura de sensores e os alarmes funcionem de forma concorrente e contínua.

A lógica central opera sobre uma Máquina de Estados Finitos:

1. **ESTADO NOMINAL:** Tudo OK. Temperatura entre 15°C e 35°C, luminosidade ideal e sem vibração. O LED Verde permanece aceso e o LCD exibe `ST:OK`.
2. **ESTADO ALERTA_AMARELO:** Anomalia leve. A temperatura foge da faixa ideal (mas não atinge níveis críticos) ou ocorre uma queda brusca de luminosidade (Luminosidade < 20), simulando um apagão interno. O LED Amarelo é acionado e o display sinaliza `ST:ATN`.
3. **ESTADO ALERTA_VERMELHO:** Risco crítico de vida ou integridade estrutural. Ativado imediatamente caso o sensor de vibração registre impacto (simulando choque de detrito) ou se a temperatura ultrapassar limites fatais (< 0°C ou > 60°C). O LED Vermelho e o Buzzer são acionados em um ciclo de pisca/bip assíncrono (250ms), e o LCD indica `ST:CRT`.

## 5. Código Desenvolvido

O código prioriza injeção de dependência e baixo acoplamento. Abaixo, destaca-se o gerenciamento da máquina de estados e o uso do `millis()`:

* **Arquivo:** [`space_monitor.ino`](./space_monitor.ino)

## 6. Resultados Obtidos

A simulação computacional validou com sucesso a arquitetura proposta para o sistema:

* **Responsividade:** O sistema reage a anomalias de forma imediata e sem atrasos percebidos na interface, comprovando a eficácia do uso da função `millis()` no fluxo principal.
* **Estabilidade do Display:** A configuração de atualização do LCD a cada 300ms na classe `DisplayManager` evitou o efeito indesejado de *flickering* (cintilação), garantindo a legibilidade constante dos dados.
* **Transição de Estados:** O sistema navegou perfeitamente entre os estados Nominal, Amarelo e Vermelho à medida que as variáveis ambientais foram manipuladas e testadas no Tinkercad.

 **[Acessar Simulação Funcional no Tinkercad](https://www.tinkercad.com/things/ecyemV6YGD1-computer-organization-architecture-sprint-2?sharecode=nEcnktbaEltNq7yBdyLeCGTqK3Pm8d0Q4sWjhI-Nn6o)**


## 7. Melhorias Futuras

Visando escalar o protótipo e alinhá-lo ainda mais ao ecossistema da Indústria Espacial e ao ODS 9 (Inovação e Infraestrutura), as seguintes evoluções são propostas:

* **Serialização de Dados (Telemetria Real):** Formatar o output do `Serial.print` em estruturas **JSON**. Isso permitirá que o sistema embarcado envie os dados em formato padrão para um gateway de comunicação (simulando telemetria de satélite).


* **Sensoriamento Adicional de Suporte de Vida:** Integração de sensores de qualidade do ar (simulando MQ-135) para detecção dos níveis de Oxigênio ($O_2$) e Dióxido de Carbono ($CO_2$) no ambiente confinado.
* **Comunicação sem fio (IoT Edge):** Migração do microcontrolador Arduino para um ESP32, possibilitando o envio dos dados reais para um dashboard em nuvem utilizando o protocolo MQTT.

## 8. Conclusão

A elaboração deste sistema validou a premissa de que a engenharia de software no setor aeroespacial não se resume a ler periféricos, mas sim a orquestrar sistemas integrados, escaláveis e preditivos. O uso de uma máquina de estados orientada a objetos elevou a qualidade do código, permitindo escalabilidade para a adição de novos sensores no futuro sem prejudicar o desempenho de processamento. Por fim, o protótipo cumpre o seu papel de monitoramento de cápsulas, garantindo que anomalias sejam detectadas e alertadas a tempo para assegurar a sobrevivência da tripulação e a estabilidade da missão.
