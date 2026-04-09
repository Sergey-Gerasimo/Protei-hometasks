# Сборка 
```bash 
make clean all 

```

# Запуск

1. создать `bases.json`
```json
[
  {
    "id": 1,
    "x": -100.0,
    "power": 100.0,
    "radius": 120.0,
    "max_connections": 4,
    "buffer_size": 10
  },
  {
    "id": 2,
    "x": 100.0,
    "power": 100.0,
    "radius": 120.0,
    "max_connections": 4,
    "buffer_size": 10
  }
]
```

2. Запустить сервер 
```bash 
 ./build/lte_server -p 5555 -c bases.json
```
3. Запусить клента 
```bash 
./build/ue -a 127.0.0.1 -p 5555 \
  --imei 1234560111223315 \
  --imsi 12345601112233 \
  --msisdn 89991112233 \
  --x -120 \
-l client2.log

```
4. Активировать клиента 
```bash 
> activate true
```

5. Запустить второго клиента 
```bash 
./build/ue -a 127.0.0.1 -p 5555 \
  --imei 1234560111223315 \
  --imsi 12345601112233 \
  --msisdn 89991112233 \
  --x -120 \
-l client2.log
```
6. Активитровать второго клиента 
```bash 
> activate true
```
7. Послать сообщение
```bash 
> sms 89991112233 "hello from Russia!"
```
