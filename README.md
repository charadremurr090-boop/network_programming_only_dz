# network_programming_only_dz

# hw02 (13.11)

<img width="1428" height="824" alt="image" src="https://github.com/user-attachments/assets/227273bd-3c92-451a-9d9c-8642ffeb377f" />

# hw03 (13.11)

Подключаем сервер и клиент:

<img width="632" height="146" alt="image" src="https://github.com/user-attachments/assets/dac0f65e-5af5-4360-b9f0-8402db8cfd96" />

<img width="431" height="203" alt="image" src="https://github.com/user-attachments/assets/6dc39502-d149-4b64-93fc-203863a135cc" />

Программа не падает, если сервер отключён, а выводит ожидаемую ошибку:

<img width="545" height="61" alt="image" src="https://github.com/user-attachments/assets/ad7ffa49-143d-4621-9fca-6a0fa7d2144f" />

Схема:

```mermaid
sequenceDiagram
    participant C as Клиент (calc_client)
    participant S as Сервер (calc_server, порт 9000)
    C->>S: SYN (seq = x)
    S-->>C: SYN-ACK (seq = y, ack = x+1)
    C->>S: ACK (ack = y+1)
    Note over C: connect() вернул 0
    C->>S: данные "2+3*4\n"
    S-->>C: данные "OK 14\n"
```
# hw04 (17.11)

Запуск сервера и трёх клиентов + проверка эхо и подключения/отключения:

<img width="1438" height="816" alt="image" src="https://github.com/user-attachments/assets/966fab05-9778-4136-a392-e25b9082f670" />

(Эссе представлено в папке hw04)

hw03 (17.11)

запуск select_server и wepoll:

<img width="1035" height="58" alt="image" src="https://github.com/user-attachments/assets/fee3fd45-5fce-4700-bd51-8b6594ae0d2f" />

клиент получает эхо:

<img width="330" height="79" alt="image" src="https://github.com/user-attachments/assets/a6be38c7-e877-4596-8e14-aee0679c4d62" />

Таблица:

| Механизм | Сложность | Предел дескрипторов | Где доступно | Когда выбирать |
|---|---|---|---|---|
| select | O(n) | FD_SETSIZE (в Windows 64) | Везде (Windows / Linux / macOS) | Простые задачи, до 60-100 соединений. |
| poll | O(n) | Без жёсткого лимита (ограничено памятью) | POSIX (Linux / macOS) | Переносимый код без лимита select, если производительность не критична. |
| epoll | O(готовых) | Память ядра (тысячи и миллионы) | Linux (на Windows через wepoll) | Высоконагруженные серверы с тысячами соединений. |
| kqueue | O(готовых) | Память ядра (тысячи и миллионы) | BSD, macOS | Аналог epoll для систем BSD/macOS. |

# hw05 (20.11)

Запуск сервера и клиента:

<img width="390" height="328" alt="image" src="https://github.com/user-attachments/assets/a4e5f136-710e-4083-a048-4d0392c68224" />

<img width="314" height="165" alt="image" src="https://github.com/user-attachments/assets/f72578fe-5eed-4759-ae54-3d5c04399cce" />

<img width="420" height="1060" alt="image" src="https://github.com/user-attachments/assets/6eed6e3e-33be-495f-8327-84a0b01c7153" />

Схема вызовов API (задание 03):

| Операция | Метод | URL | Тело запроса | Успех | Ошибки |
|---|---|---|---|---|---|
| Список | GET | `/api/items` | — | 200 + массив | — |
| Получить один | GET | `/api/items/{id}` | — | 200 + объект | 404 |
| Создать | POST | `/api/items` | `{"title":"..."}` | 201 + объект, заголовок `Location` | 400 (нет/неверный title) |
| Изменить | PUT | `/api/items/{id}` | `{"title":"..."}` | 200 + объект | 400, 404 |
| Удалить | DELETE | `/api/items/{id}` | — | 204 без тела | 404 |
| Другой метод или адрес | любой | `/api/...` | — | — | 404 |

Статические файлы (задание 01):

| Метод | URL | Ответ | Content-Type |
|---|---|---|---|
| GET | `/hello.txt` | содержимое файла, 200 | text/plain |
| GET | `/data.json` | содержимое файла, 200 | application/json |
| GET | `/нет.txt` | 404 | text/plain |
| GET | `/../server.c` | 400 (защита от `..`) | text/plain |

# hw06 (27.11)

Проверка сервера и чата + кадры:

<img width="1444" height="830" alt="image" src="https://github.com/user-attachments/assets/822b3b76-d4e3-4c8d-8e7c-e67ba0eb32ad" />

<img width="229" height="134" alt="image" src="https://github.com/user-attachments/assets/49e85922-9336-4dca-ad52-e36bd0f007a1" />

Сравнение protobuf и JSON:

<img width="698" height="162" alt="image" src="https://github.com/user-attachments/assets/86c780a3-1450-410e-ad6e-27d06d94a432" />

*Зачем клиент маскирует данные?:*

Маска не шифрует данные: ключ передаётся прямо рядом с ними, так что перехватчик легко её снимет. Она защищает не от подслушивания, а от атаки на промежуточные устройства, которые могут принять поток WebSocket за обычный HTTP.

# hw06_2 (19.11)

Запуск сервера и клиентов:

<img width="717" height="817" alt="image" src="https://github.com/user-attachments/assets/089c10ec-44eb-43a9-b5b3-f082193dd3fe" />

(README и Эссе можно найти в папке hw06_2)

# hw07 (26.11)

Запуск сервера, клиента и бенчмарка (сделано на Python):

<img width="768" height="798" alt="{44975596-BCA7-4353-8907-E278CEF6C249}" src="https://github.com/user-attachments/assets/701b8d1e-560f-4a6a-8a38-af0c6fbef204" />

# hw09 (27.11)

Хеши и HMAC:

<img width="623" height="159" alt="image" src="https://github.com/user-attachments/assets/40dd1d9d-c308-4663-94ba-5f0d98f6c42e" />

Сертификат:

<img width="1901" height="283" alt="image" src="https://github.com/user-attachments/assets/3f105e89-a6d8-4660-a6c9-0144c1445b4b" />

Сервер и проверка:

<img width="405" height="49" alt="{B31653C0-E0FE-4F48-A904-BC72649E8A56}" src="https://github.com/user-attachments/assets/2c2fa54e-bf4b-4146-a1ec-41c6167166c1" />

Клиент:

<img width="823" height="1044" alt="{48B62B93-9B44-4DC6-9A0F-005D31EAA45B}" src="https://github.com/user-attachments/assets/3b39f480-7a13-4621-8b32-5dacd7128b5b" />

<img width="863" height="642" alt="{2D9DF9C3-D1A0-460D-ADD6-AD242DE6A5EE}" src="https://github.com/user-attachments/assets/fc2d0fe0-aefc-4ea6-9ee8-add608c4975b" />

<img width="290" height="87" alt="{CE50C8ED-24E1-496F-95D6-6E6871FA765D}" src="https://github.com/user-attachments/assets/c2f0ba75-14a1-46eb-b86a-4ad2f1a17350" />

Сервер:

<img width="422" height="111" alt="{9B574517-3EB4-4836-B93E-812AC554FB6A}" src="https://github.com/user-attachments/assets/1cb1901c-3fbc-46c3-ad12-4cd515a51896" />

Разбор цепочки:

Цепочка сервера состоит из одного самоподписанного сертификата (issuer = subject, глубина 0), поэтому клиент не доверяет ему без явного указания --cacert cert.pem. Имя localhost входит в SAN, срок действия — один год, так что проверки имени и срока проходят, а нарушена только цепочка доверия до корня из хранилища.

# hw_10 (10.12)

Создание сертефиката:

<img width="705" height="161" alt="{051F8BF6-5BD2-4552-AF93-F7A8707C24A2}" src="https://github.com/user-attachments/assets/f8a2a2d7-86ac-4639-be80-be3d6ec41818" />

Запуск сервера и отправка с килента:

<img width="370" height="289" alt="{B9E9EE3F-25C6-4469-AA57-35929A49F024}" src="https://github.com/user-attachments/assets/f95f64ea-1290-4e05-86b5-a0fbcfe1c324" />

Клиент:

<img width="1190" height="486" alt="{D32D4DCF-B168-4199-8E0C-ADAA89E2534A}" src="https://github.com/user-attachments/assets/5878ecf5-b078-47d0-9658-613cf94a64c8" />

Эссе: 

Для такого API выбран JWT, потому что токен проверяется по подписи без хранилища сессий. Недостаток в том, что токен нельзя отозвать до истечения срока, поэтому срок жизни короткий

# hw_11 (18.12)

SQL-инъекция:

<img width="713" height="281" alt="image" src="https://github.com/user-attachments/assets/75743ed5-0a99-4bef-9dd5-72bb181b934c" />

Очередь соединений:

(Сервер)

<img width="588" height="84" alt="image" src="https://github.com/user-attachments/assets/185da59e-3da0-4bf5-8ba3-beead31b1ddb" />
<img width="196" height="77" alt="{49663945-61C7-4C21-87C9-6CFE555CA805}" src="https://github.com/user-attachments/assets/156c6a87-3c7a-40c2-8ae0-3a66031d659e" />

(Клиент)

<img width="291" height="210" alt="{07012487-CCD0-4F43-BB99-12E6E07C3889}" src="https://github.com/user-attachments/assets/8988a6dc-f352-488a-93b3-3682277d805e" />

# hw_12 (21.12)

Накладные расходы и MTU:

<img width="545" height="428" alt="{3D37B82F-9BDB-41DB-B59B-4220DC5731FB}" src="https://github.com/user-attachments/assets/9d91fa2d-97d7-4d42-a3c2-1092e80eed28" />

Создаём ключи и после добавляем их по принципу:
<nodeA_private_key> → содержимое privatekey_A
<nodeB_public_key> → содержимое publickey_B

<img width="498" height="192" alt="image" src="https://github.com/user-attachments/assets/138af2fa-968f-4c19-8669-e82fffb0887c" />

<img width="493" height="119" alt="{62C174EC-C5DF-452E-8100-792080CE4D78}" src="https://github.com/user-attachments/assets/1fc35e38-b5dd-42e9-9cdf-fb807e39e6f8" />

Тест соединения:

<img width="592" height="688" alt="{9F4C3222-CF0F-4C95-B2E9-F005C775D750}" src="https://github.com/user-attachments/assets/67f453c8-7eb3-4002-93b2-ae3a258c05fb" />
<img width="658" height="755" alt="{324E322E-2B77-4278-A876-C454B54A95F8}" src="https://github.com/user-attachments/assets/a0401d20-37ac-41e0-b429-9f1f26f8b1ee" />
<img width="451" height="229" alt="{267A4876-15F2-4E65-9BF1-41EDAC3E2293}" src="https://github.com/user-attachments/assets/ba4ba444-9ba2-4f74-b6bd-33d4c8fd0d4b" />

# hw_13 (22.12)

DHT-таблица:

<img width="448" height="389" alt="image" src="https://github.com/user-attachments/assets/cf513f3b-f247-442d-8509-655635cd9b09" />

Таблица IPC:

<img width="438" height="52" alt="{F7498ABA-FA02-4F67-A697-C32022004586}" src="https://github.com/user-attachments/assets/e1b198d4-daac-4918-a1ea-b0b37f809c84" />

Unix domain socket бенчмарк:

<img width="435" height="53" alt="{E8C7AB4E-EA33-42B1-BC57-61617FACD7BC}" src="https://github.com/user-attachments/assets/95062b79-368d-4bf7-8cff-c23f16d7612a" />

<img width="1191" height="400" alt="image" src="https://github.com/user-attachments/assets/8ebc10fd-0b44-4408-b7f1-a4ddd1aceab1" />


Shared memory бенчмарк:

<img width="490" height="344" alt="{9E56DE54-5440-49E3-BE83-EC861520F782}" src="https://github.com/user-attachments/assets/b23a15c0-636f-4315-a0a2-3d0e800ddb5e" />


