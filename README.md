# WebSite-Esp32-Controller

Um pequeno projeto usando o microcontrolador Esp32 para começar a entender a rede de computadores e eletrônica funcionando coletivamente. Nesse projeto, criaremos um pequeno site web só com front-end para mandar as requisições que o cliente (sua máquina) irá mandar para o servidor (ESP32) em questão do estado dos leds, com a função de ligá-los e desligá-los.

## Montagem do Circuito

![Imagem ilustrativa para ajudar a como montar seu circuito](assets/circuito.jpeg)

Pode-se usar qualquer pino disponível na placa; caso escolha um diferente, faça a alteração no código.


* **Fios:** ligados no ânodo (perna maior do LED).
* **Resistores:** ligados no cátodo (perna menor do LED).
* **GND:** não esqueça de ligar o GND à placa (fio preto).
