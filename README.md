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
