# API Compass

**Оглавление:**
- [Описание аутентификации в приложении](#описание-аутентификации-в-приложении)
- [Аутентификация на сайте](#аутентификация-на-сайте)
- [Аутентификация в приложении](#аутентификация-в-приложении)
- [Пользователь взаимодействует с чатами](#пользователь-взаимодействует-с-чатами)
- [Пользователь взаимодействует с сообщениями](#пользователь-взаимодействует-с-сообщениями)
- [WS соединения](#ws-соединения)


### Введение:

В документации используются шаблонные переменные, которые необходимо заменить на актуальные значения:
- `{domain}` — ваш домен, где развернут Compass (например, compass.example.com).
- `{company_id}` — идентификатор пространства (по умолчанию у первого пространства ID = 1).

Чтобы получить список доступных пространств и их ID, используйте метод API:
`v1/company/getList`.  
ID пространства также можно найти в приложении, открыв свою карточку в нужном пространстве (для этого у аккаунта должно быть право «Управление ботами»).

Дополнительные обозначения:
- Переменные в фигурных скобках `{}` используются в URL и должны заменяться на ваши значения без скобок:  
https://`{domain}`/d1/`{company_id}`/api/v1/ → https://`compass.example.com`/d1/`1`/api/v1/
- Переменные в угловых скобках `<>` используются в заголовках и заменяются полностью, включая сами скобки:  
Authorization: Bearer `<token>` → Authorization: Bearer `abc123xyz`

---

# Описание аутентификации в приложении

## Аутентификация в API: Authorization или Cookies

В приложении поддерживаются два способа передачи токена для аутентификации:

- **заголовок Authorization**;
- **cookies**.

Заголовок `Authorization` содержит тот же токен, что и `cookies`, но его использование позволяет игнорировать установку `cookies`, приходящих с сервера.

### Pivot и Company в системе аутентификации

В нашей системе аутентификация строится на двух уровнях: `pivot` и `company`. Эти сущности отвечают за авторизацию пользователей и управление доступами к разным пространствам внутри платформы.

#### Аутентификация через Pivot
Аутентификация начинается с `pivot` – центрального узла, который отвечает за проверку учетных данных пользователя. После успешного входа система выдает токен авторизации `Pivot`, который подтверждает, что пользователь имеет доступ к платформе.

#### Company – отдельные пространства внутри системы
После аутентификации через `pivot` пользователь получает доступ к одному или нескольким `company` – это независимые инстансы mysql (пространства) со своими данными, пользователями и настройками.
Для взаимодействия с конкретным пространством `company` требуется свой токен авторизации, который выдается после обращения к соответствующему API.

#### Важно:
- Для `pivot` и каждого `company` используется свой уникальный заголовок `Authorization`, полученный при аутентификации.
- Токен для `pivot` или `company` остается активным до момента получения нового.

### 1. Получение первичного токена (Pivot)

Перед тем как выполнять запросы к API, необходимо получить первичный токен `pivot`.

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/start/`

#### Заголовки запроса:
| Заголовок     | Тип значения | Пример значения | Описание                             |
|---------------|--------------|-----------------|--------------------------------------|
| Authorization | string       | None            | Токен отсутствует при первом запросе |

<details>
  <summary>Пример JSON-ответа</summary>
- [Описание аутентификации в приложении](#auth-description)

  ```json
  {
    "type": "authorization",
    "data": {
      "action": "set",
      "data": {
        "unique": "pivot_authorization_token",
        "token": "Bearer <pivot_token>"
      }
    }
  }
  ```
</details>

После получения токена все запросы к `pivot` должны передавать этот токен в заголовке `Authorization`:

```
Authorization: Bearer <pivot_token>
```

Токен будет использоваться, пока сервер не пришлёт новый.

---

### 2. Получение токена пространства (Company)
<a name="token-company"></a>

После первичной аутентификации `pivot` для работы с конкретным пространством необходимо получить новый первичный токен `company`.

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/auth/tryLogin`

#### Заголовки запроса:
| Заголовок     | Тип значения | Пример значения         | Описание                      |
|---------------|--------------|-------------------------|-------------------------------|
| Authorization | string       | Bearer `<pivot_token>`  | Токен аутентификации `Pivot`  |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "type": "authorization",
    "data": {
      "action": "set",
      "data": {
        "unique": "1_company_authorization_token",
        "token": "Bearer <company_token>"
      }
    }
  }
  ```
</details>

Теперь этот токен используется для всех запросов внутри отдельного пространства:

```
Authorization: Bearer <company_token>
```

Для разных пространств токены будут разными.

---

### 3. Динамическое обновление токенов

Сервер может в ответе любого метода вернуть новый `Authorization`-токен как для `pivot`, так и для каждого пространства `company`. Если это произошло, необходимо немедленно начать использовать новый токен в последующих запросах.

---

# Аутентификация на сайте

## Описание принципа работы

Методы аутентификации в данном разделе предназначены для обеспечения входа пользователей в систему.
Они позволяют пройти аутентификацию через LDAP. 
Весь порядок выполнения API-методов описан в схеме `Аутентификация на сайте`, сами API-методы описаны ниже.

## Схема "Аутентификация на сайте"

![](https://file1.getcompass.com/files/c2/572/d71/f85/1f8/7e1/8242e9bff4eced02.png)

## API-методы аутентификации на сайте

### Начальный метод 

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/pivot/api/onpremiseweb/global/start/`

#### Заголовки запроса:
| Заголовок    | Тип значения | Пример значения | Описание                |
|--------------|--------------|-----------------|-------------------------|
| User-Agent   | string       | `Mozilla/5.0`   | Агент пользователя      |
| Accept       | string       | `*/*`           | Ожидаемый формат ответа |

#### Параметры запроса:
| Параметр | Тип значения | Пример значения | Описание |
|----------|--------------|-----------------|----------|
| -        | -            | -               | -        |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                        | Описание                  |
|-----------------|--------------|----------------------------------------|---------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`       | Формат данных в ответе    |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate`  | Политика кеширования      |

#### Параметры ответа:
| Параметр                            | Тип значения | Пример значения                           | Описание                                          |
|-------------------------------------|--------------|-------------------------------------------|---------------------------------------------------|
| status                              | string       | `ok`                                      | Статус ответа сервера                             |
| server_time                         | integer      | `1710000000`                              | Время ответа сервера                              |
| response.available_auth_method_list | array        | `['phone_number', 'mail', 'sso']`         | Список доступных методов аутентификации           |
| response.is_authorized              | integer      | `0`                                       | Авторизован ли пользователь (0 - нет, 1 - да)     |
| response.need_fill_profile          | integer      | `0`                                       | Требуется ли заполнение профиля (0 - нет, 1 - да) |
| response.captcha_public_data        | object       | `{...}`                                   | Публичные ключи капчи                             |
| response.sso_protocol               | string       | `ldap`                                    | Протокол единого входа (SSO)                      |
| response.server_version             | string       | `5.3.0`                                   | Версия сервера                                    |
| response.user_info                  | null         | `null`                                    | Информация о пользователе (если авторизован)      |
| response.dictionary                 | object       | `{...}`                                   | Текстовые значения интерфейса                     |
| response.restrictions               | object       | `{...}`                                   | Доступные ограничения для пользователя            |
| response.connect_check_url          | string       | `https://ya.ru/`                          | URL для проверки соединения                       |
| response.download_app_url           | string       | `https://update-onpremise.getcompass.ru/` | URL для скачивания приложения                     |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "server_time": 1710000000,
    "response": {
        "is_authorized": 0,
        "need_fill_profile": 0,
        "captcha_public_key": "",
        "captcha_public_data": {
            "provider_list": {
                "enterprise_google": { "client_public_key": "" },
                "yandex_cloud": { "client_public_key": "" }
            }
        },
        "available_auth_method_list": ["phone_number", "mail", "sso"],
        "sso_protocol": "ldap",
        "dictionary": {
            "auth_sso_start_button_text": "Войти через корп. портал (SSO LDAP)",
            "auth_sso_ldap_description_text": "Введите username и пароль от учетной записи LDAP"
        },
        "server_version": "5.3.0",
        "user_info": null,
        "restrictions": {
            "profile": {
                "phone_change_enabled": 1,
                "mail_change_enabled": 1,
                "name_change_enabled": 1,
                "avatar_change_enabled": 1,
                "badge_change_enabled": 1,
                "description_change_enabled": 1,
                "status_change_enabled": 1
            }
        },
        "connect_check_url": "https://ya.ru/",
        "download_app_url": "https://update-onpremise.getcompass.ru/"
    }
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание            |
|------------|--------|---------------------|
| 200        | -      | Успешно             |
| 500        | -      | Сервер недоступен   |

---

### Аутентификация через LDAP

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/federation/api/onpremiseweb/ldap/auth/tryAuthenticate/`

#### Заголовки запроса:
| Заголовок    | Тип значения | Пример значения                                   | Описание                   |
|--------------|--------------|---------------------------------------------------|----------------------------|
| User-Agent   | string       | `Mozilla/5.0`                                     | Идентификатор пользователя |
| Content-Type | string       | `application/x-www-form-urlencoded;charset=UTF-8` | Формат данных в запросе    |
| Accept       | string       | `*/*`                                             | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр  | Тип значения | Пример значения | Описание                     |
|-----------|--------------|-----------------|------------------------------|
| username  | string       | `test`          | Логин пользователя для входа |
| password  | string       | `Mypassword123` | Пароль пользователя          |

#### Заголовки ответа:
| Заголовок      | Тип значения | Пример значения                       | Описание                |
|----------------|--------------|---------------------------------------|-------------------------|
| Content-Type   | string       | `application/json;charset=UTF-8`      |  Формат данных в ответе |
| Cache-Control  | string       | `no-store, no-cache, must-revalidate` | Политика кеширования    |

#### Параметры ответа:
| Параметр                 | Тип значения | Пример значения                        | Описание                  |
|--------------------------|--------------|----------------------------------------|---------------------------|
| status                   | string       | `ok`                                   | Статус ответа сервера     |
| response.ldap_auth_token | string       | `b74bc66f-2516-4960-adfb-ee5e4fa851c0` | Токен аутентификации LDAP |
| server_time              | integer      | `1710000000`                           | Время ответа сервера      |


<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
      "ldap_auth_token": "b74bc66f-2516-4960-adfb-ee5e4fa851c0"
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка  | Описание                     |
|------------|---------|------------------------------|
| 200        | -       | Успешно                      |
| 200        | 1708001 | Переданы некорректные данные |
| 200        | 423     | Лимит на ввод данных         |
| 400        | -       | Не переданы данные           |
| 500        | -       | Сервер недоступен            |

---

### Инициализация аутентификации через LDAP

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/pivot/api/onpremiseweb/auth/ldap/begin/`

#### Заголовки запроса:
| Заголовок    | Тип значения | Пример значения                                   | Описание                   |
|--------------|--------------|---------------------------------------------------|----------------------------|
| User-Agent   | string       | `Mozilla/5.0`                                     | Идентификатор пользователя |
| Content-Type | string       | `application/x-www-form-urlencoded;charset=UTF-8` | Формат данных в запросе    |
| Accept       | string       | `*/*`                                             | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр         | Тип значения | Пример значения                         | Описание                    |
|------------------|--------------|-----------------------------------------|-----------------------------|
| ldap_auth_token  | string       | `4e033d25-3a4d-4699-b589-d6d2726afdec`  | Токен аутентификации LDAP   |

#### Заголовки ответа:
| Заголовок      | Тип значения | Пример значения                        | Описание               |
|----------------|--------------|----------------------------------------|------------------------|
| Content-Type   | string       | `application/json;charset=UTF-8`       | Формат данных в ответе |
| Cache-Control  | string       | `no-store, no-cache, must-revalidate`  | Политика кеширования   |

#### Параметры ответа:
| Параметр                         | Тип значения | Пример значения                                         | Описание                                                       |
|----------------------------------|--------------|---------------------------------------------------------|----------------------------------------------------------------|
| status                           | string       | `ok`                                                    | Статус ответа сервера                                          |
| response.authentication_token    | string       | `6o4nHoxhZqqAVCLneGW7tG...xscJK5aP48PsZJTcoQ7WiidPEjN`  | Токен аутентификации                                           |
| response.is_registration         | integer      | `0`                                                     | Признак регистрации (1 — новый пользователь, 0 — существующий) |
| response.user_info               | object       | `{"user_id": 160004, "full_name": "test"}`              | Информация о пользователе                                      |
| response.integration_action_list | array        | `["action1", "action2"]`                                | Список интеграционных действий                                 |
| server_time                      | integer      | `1710000000`                                            | Время ответа сервера                                           |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
      "authentication_token": "6o4nHoxhZqqAVCLneGW7tG2pemE...LTxmRBxscJK5aP48PsZJTcoQ7WiidPEjN",
      "is_registration": 0,
      "user_info": {
        "user_id": 160004,
        "full_name": "test"
      },
      "integration_action_list": ["action1", "action2"]
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        | -      | Успешно                                          |
| 400        | -      | Не переданы данные, переданы некорректные данные |
| 500        | -      | Сервер недоступен                                |

---

### Генерация токена для аутентификации в приложение

**Метод:** `POST`  
**URL запроса:** `https://{domain}/pivot/api/onpremiseweb/auth/generateToken/`

#### Заголовки запроса:
| Заголовок    | Тип значения | Пример значения                                   | Описание                    |
|--------------|--------------|---------------------------------------------------|-----------------------------|
| User-Agent   | string       | `Mozilla/5.0`                                     | Идентификатор пользователя  |
| Content-Type | string       | `application/x-www-form-urlencoded;charset=UTF-8` | Формат данных в запросе     |
| Accept       | string       | `*/*`                                             | Ожидаемый формат ответа     |

#### Параметры запроса:
| Параметр              | Тип значения | Пример значения | Описание                             |
|-----------------------|--------------|-----------------|--------------------------------------|
| login_type (optional) | integer      | `102`           | Тип логина, для `sso` значение `102` |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                         | Описание                 |
|-----------------|--------------|-----------------------------------------|--------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`        | Формат данных в ответе   |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate`   | Политика кеширования     |


#### Параметры ответа:
| Параметр                      | Тип значения | Пример значения           | Описание                              |
|-------------------------------|--------------|---------------------------|---------------------------------------|
| status                        | string       | `ok`                      | Статус ответа сервера                 |
| response.authentication_token | string       | `P4AKpAJ15Yrsj9i9Sgpc...` | Токен аутентификации                  |
| response.expires_at           | integer      | `1710000000`              | Время окончания сеанса аутентификации |
| server_time                   | integer      | `1710000000`              | Время ответа сервера                  |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
        "authentication_token": "P4AKpAJ15Yrsj9i9SgpcAhwnfvdcBATges...pyvz6ZLcUdi57PDotbGhzSWw4TUPWn4Rwx1Ug",
        "expires_at": 1710000000
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка  | Описание                     |
|------------|---------|------------------------------|
| 200        | -       | Успешно                      |
| 400        | -       | Переданы некорректные данные |
| 401        | -       | Невалидная сессия/токен      |
| 500        | -       | Сервер недоступен            |

---

# Аутентификация в приложении

## Описание принципа работы

Этот раздел описывает API-методы для аутентификации пользователя в приложении, пространстве и получение стартовой информации пользователя.
Весь порядок выполнения API-методов описан в схеме `Аутентификация в приложении`, сами API-методы описаны ниже.

## Схема "Аутентификация в приложении"

![](https://file1.getcompass.com/files/c2/cbc/a88/7b2/e89/12e/70ddcfebfd970a09.png)

## API-методы аутентификации в приложении и пространстве

### Начальный запрос

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/start/`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                | Описание                   |
|-----------------------|--------------|------------------------------------------------|----------------------------|
| Authorization         | string       | `None`                                         | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                        | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`         | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`  | Идентификатор пользователя |
| Accept                | string       | `application/json`                             | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр | Тип значения | Пример значения | Описание |
|----------|--------------|-----------------|----------|
| -        | -            | -               | -        |

#### Заголовки ответа:
| Заголовок      | Тип значения | Пример значения                       | Описание                  |
|----------------|--------------|---------------------------------------|---------------------------|
| Content-Type   | string       | `application/json;charset=UTF-8`      | Формат данных в ответе    |
| Cache-Control  | string       | `no-store, no-cache, must-revalidate` | Политика кеширования      |

#### Параметры ответа:
| Параметр                   | Тип значения | Пример значения             | Описание параметра                                            |
|----------------------------|--------------|-----------------------------|---------------------------------------------------------------|
| status                     | string       | `ok`                        | Статус ответа сервера                                         |
| response.start_url         | string       | `https://example.com/start` | URL запуска                                                   |
| response.connect_check_url | string       | `https://example.com/check` | URL проверки соединения                                       |
| response.version           | string       | `5.3.0`                     | Версия сервера                                                |
| server_time                | integer      | `1710000000`                | Время ответа сервера                                          |
| response.service_data      | object       | `{...}`                     | Дополнительные данные сервисов                                |
| response.url_list          | object       | `{...}`                     | Список URL-адресов                                            |
| actions[0].data.data.token | string       | `Bearer UHhQUGNFelR...`     | `token` если используете аутентификацию через `Authorization` |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
        "start_url": "https://{domain}/pivot/",
        "connect_check_url": "https://ya.ru/",
        "version": "5.3.0",
        "url_list": {
            "pivot": "https://{domain}/pivot/",
            "announcement": "https://{domain}/announcement/",
            "billing": "https://payment.getcompass.com/",
            "partner": "",
            "captcha": "https://{domain}/captcha/",
            "captcha_enterprise": "https://{domain}/captcha/enterprise/",
            "yandex_captcha": "https://{domain}/captcha/yandex/",
            "join": "https://{domain}/join/",
            "join_variety": [
                "https://{domain}/join/"
            ],
            "invite": "https://{domain}/invite/",
            "premise": "https://{domain}/premise/",
            "solution": "",
            "video_conference": "https://{domain}/c/",
            "video_conference_node_list": [
                {
                    "link": "https://{domain}/",
                    "updated_at": 1736153331
                }
            ],
            "electron_update": "https://update-onpremise.getcompass.ru/",
            "electron_update30": "https://update-onpremise.getcompass.ru/last/",
            "electron_update_cdn": "https://update.getcompass.ru/electron/onpremise-compass/"
        },
        "service_data": {
            "dsn": {
                "electron": "",
                "android": "",
                "ios": ""
            }
        }
    },
    "server_time": 1742357146,
    "actions": [
        {
            "type": "authorization",
            "data": {
                "action": "set",
                "data": {
                    "unique": "pivot_authorization_token",
                    "token": "Bearer UHhQUGNFelRXVkHFnQT...TEYvRlp0Qy9PTT0="
                }
            }
        }
    ]
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание          |
|------------|--------|-------------------|
| 200        | -      | Успешно           |
| 500        | -      | Сервер недоступен |

---

### Аутентификация в приложении

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/pivot/api/v2/auth/tryAuthenticationToken`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <pivot_authorization_token>`               | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр              | Тип значения | Пример значения                            | Описание              |
|-----------------------|--------------|--------------------------------------------|-----------------------|
| authentication_token  | string       | `2K97Bc7GzHW39X6cg8...Q7LoUrTzzpUvSEdyr`   | Токен аутентификации  |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                       | Описание                   |
|-----------------|--------------|---------------------------------------|----------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`      | Формат данных в ответе     |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate` | Политика кеширования       |

#### Параметры ответа:
| Параметр                   | Тип значения | Пример значения         | Описание параметра                                                        |
|----------------------------|--------------|-------------------------|---------------------------------------------------------------------------|
| status                     | string       | `ok`                    | Статус ответа сервера                                                     |
| response.join_link_info    | object       | `{...}`                 | Информация о ссылке приглашения                                           |
| response.server_time       | integer      | `1710000000`            | Время ответа сервера                                                      |
| actions[0].data            | object       | `{...}`                 | Информация о пользователе                                                 |
| actions[1].data.data.token | string       | `Bearer UHhQUGNFelR...` | Обновленный `token` если используете аутентификацию через `Authorization` |


<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
      "join_link_info": {},
      "server_time": 1710000000
    },
    "actions": [
        {
          "type": "profile",
          "data": {
            "logged_in": 1,
            "active_onboarding_list": [],
            "is_can_create_company": 0,
            "user_id": 160004,
            "user": {
              "user_id": 160004,
              "type": "user",
              "is_verified": 0,
              "full_name": "Admin",
              "data": {},
              "avatar_color": "grass"
            },
            "has_phone": 1,
            "phone_mask": "+79*******99",
            "has_mail": 1,
            "mail_mask": "te*t@example.com"
          }
        },
        {
          "type": "authorization",
          "data": {
            "action": "set",
            "data": {
              "unique": "pivot_authorization_token",
              "token": "Bearer UHhQUGNFelR...5K200bDFmMzcvT0svdz0="
            }
          }
        }
    ]
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка  | Описание                                         |
|------------|---------|--------------------------------------------------|
| 200        |         | Успешно                                          |
| 200        | 1215001 | Токен аутентификации недействителен              |
| 200        | 1215002 | Пользователь уже авторизован                     |
| 200        | 1215003 | Авторизация запрещена на платформе               |
| 400        |         | Не переданы данные, переданы некорректные данные |
| 500        |         | Сервер недоступен                                |

---

### Получение информации о приложении и клиенте

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/pivot/api/v1/global/doStart`

#### Заголовки запроса:
| Заголовок              | Тип значения | Пример значения                                    | Описание                   |
|------------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization          | string       | `Bearer <pivot_authorization_token>`               | Токен авторизации          |
| Authorization-Control  | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id         | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent             | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type           | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                 | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр            | Тип значения | Пример значения                        | Описание                            |
|---------------------|--------------|----------------------------------------|-------------------------------------|
| lang                | string       | `ru`                                   | Язык приложения                     |
| app_version         | string       | `5.15.5`                               | Версия приложения                   |
| uuid (optional)     | string       | `e09b8387-26fe-52e0-b8d2-7fd9a5c38b33` | Уникальный идентификатор устройства |
| platform (optional) | string       | `electron`                             | Платформа устройства                |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                       | Описание                 |
|-----------------|--------------|---------------------------------------|--------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`      | Формат данных в ответе   |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate` | Политика кеширования     |

#### Параметры ответа:
| Параметр                          | Тип значения | Пример значения                                  | Описание параметра                 |
|-----------------------------------|--------------|--------------------------------------------------|------------------------------------|
| status                            | string       | `ok`                                             | Статус ответа сервера              |
| response.server_time              | integer      | `1710000000`                                     | Время ответа сервера               |
| response.time_zone                | integer      | `10800`                                          | Часовой пояс сервера               |
| response.app_config               | object       | `{}`                                             | Конфигурация приложения            |
| response.lang                     | string       | `ru`                                             | Язык клиента                       |
| response.captcha_public_key       | object       | `{}`                                             | Публичный ключ капчи               |
| response.captcha_public_data      | object       | `{}`                                             | Публичные ключи капчи              |
| response.ws_url                   | string       | `wss://{domain}/pivot/ws`                        | URL для WebSocket соединения       |
| response.ws_token                 | string       | `pivot:3d941289c948ca4449867f42e7dceb4eefa4e0de` | Токен для WebSocket                |
| response.notification_preferences | object       | `{}`                                             | Настройки уведомлений пользователя |
| response.call_preferences         | object       | `{}`                                             | Настройки звонков                  |
| response.userbot_preferences      | object       | `{}`                                             | Данные для бота                    |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
      "server_time": 1710000000,
      "time_zone": 10800,
      "app_config": {},
      "lang": "ru",
      "captcha_public_key":  "dqwdq42JKD...",
      "captcha_public_data": {
          "provider_list": {
              "enterprise_google": {
                  "client_public_key": "dqwdq42JKD..."
              },
              "yandex_cloud": {
                  "client_public_key": ""
              }
          }
      },
      "ws_token": "pivot:3d941289c948ca4449867f42e7dceb4eefa4e0de",
      "ws_url": "wss://{domain}/pivot/ws",
      "notification_preferences": {
        "is_snoozed": 0,
        "snoozed_until": 0,
        "is_snoozed_for_group_messages": 0,
        "is_enabled_for_messages": 1,
        "is_enabled_for_threads": 1,
        "is_enabled_for_invites": 1,
        "has_notification_token": 0,
        "has_voip_token": 0
      },
      "call_preferences": {
        "constants": [{ "name": "max_member_limit", "value": 16 }],
        "active_call": {}
      },
      "userbot_preferences": {
        "api_documentation_url": "https://github.com/getCompass/userbot"
      }
    }
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание           |
|------------|--------|--------------------|
| 200        | -      | Успешно            |
| 400        | -      | Не переданы данные |
| 500        | -      | Сервер недоступен  |

---

### Получение списка пространств пользователя

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/pivot/api/v1/company/getList`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <pivot_authorization_token>`               | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                 | Тип значения | Пример значения | Описание                                                                |
|--------------------------|--------------|-----------------|-------------------------------------------------------------------------|
| only_active (optional)   | integer      | `1`             | Какие пространства вернуть: 0 - все, 1 - только активные (по умолчанию) |
| limit (optional)         | integer      | `10`            | Количество возвращаемых пространств (по умолчанию 50)                   |
| min_order (optional)     | integer      | `0`             | Значение для пагинации, полученное в прошлом ответе (по умолчанию 0)    |

#### Заголовки ответа:
| Заголовок      | Тип значения | Пример значения                       | Описание                  |
|----------------|--------------|---------------------------------------|---------------------------|
| Content-Type   | string       | `application/json;charset=UTF-8`      | Формат данных в ответе    |
| Cache-Control  | string       | `no-store, no-cache, must-revalidate` | Политика кеширования      |

#### Параметры ответа:
| Параметр                            | Тип значения | Пример значения | Описание параметра                                           |
|-------------------------------------|--------------|-----------------|--------------------------------------------------------------|
| status                              | string       | `ok`            | Статус ответа сервера                                        |
| response.company_list               | object       | `[{},{},..]`    | Список пространств пользователя и информация о пространствах |
| response.company_list[0].company_id | integer      | `1`             | ID пространства (у первого пространства ID=1)                |
| response.min_order                  | integer      | `0`             | Значение для пагинации по списку пространств                 |
| server_time                         | integer      | `1710000000`    | Время ответа сервера                                         |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
      "company_list": [
        {
          "company_id": 1,
          "client_company_id": "193c515d-4522-453f-a72b-76d85fd86cbb",
          "name": "Test Company",
          "avatar_color_id": 7,
          "status": "active",
          "order": 1,
          "creator_user_id": 160004,
          "member_count": 2,
          "guest_count": 0,
          "url": "{domain}/d1/1",
          "created_at": 1710000000,
          "updated_at": 1710000000,
          "avatar_file_key": "",
          "data": {
            "inviter_user_id": 0,
            "inviter_full_name": "",
            "inviter_avatar_file_key": "",
            "inviter_avatar_color": "",
            "approved_user_id": 0,
            "approved_full_name": "",
            "approved_avatar_file_key": "",
            "approved_avatar_color": ""
          }
        }
      ],
      "min_order": 0
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                |
|------------|--------|-----------------------------------------|
| 200        | -      | Успешно                                 |
| 200        | 657    | Передан некорректный параметр `limit`   |
| 200        | 658    | Передан некорректный параметр пагинации |
| 400        | -      | Переданы некорректные данные            |
| 401        | -      | Не авторизован                          |
| 500        | -      | Сервер недоступен                       |

---

### Получение токена пользователя для авторизации в пространстве

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/pivot/api/v1/pivot/security/getUserCompanySessionToken`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <pivot_authorization_token>`               | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр     | Тип значения | Пример значения | Описание                   |
|--------------|--------------|-----------------|----------------------------|
| company_id   | integer      | `1`             | Идентификатор пространства |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                          | Описание                 |
|-----------------|--------------|------------------------------------------|--------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`         | Формат данных в ответе   |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate`    | Политика кеширования     |

#### Параметры ответа:
| Параметр                            | Тип значения | Пример значения                        | Описание параметра                           |
|-------------------------------------|--------------|----------------------------------------|----------------------------------------------|
| status                              | string       | `ok`                                   | Статус ответа сервера                        |
| response.user_company_session_token | string       | `5ea5de14-0e9d-4661-b72e-6222686b026f` | Сессионный токен пользователя в пространстве |
| server_time                         | integer      | `1710000000`                           | Время ответа сервера                         |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
      "user_company_session_token": "5ea5de14-0e9d-4661-b72e-6222686b026f"
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        |        | Успешно                                          |
| 200        | 1002   | Пользователь не является участником пространства |
| 200        | 658    | Передан некорректный параметр пагинации          |
| 400        |        | Не переданы данные, переданы некорректные данные |
| 401        | -      | Не авторизован                                   |
| 500        | -      | Сервер недоступен                                |

---

### Аутентификация в пространстве

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/auth/tryLogin`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <pivot_authorization_token>`               | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                      | Тип значения | Пример значения                        | Описание                                      |
|-------------------------------|--------------|----------------------------------------|-----------------------------------------------|
| user_id                       | integer      | `160004`                               | Идентификатор пользователя                    |
| user_company_session_token    | string       | `5ea5de14-0e9d-4661-b72e-6915686b026f` | Токен пользователя для доступа к пространству |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                        | Описание                 |
|-----------------|--------------|----------------------------------------|--------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`       | Формат данных в ответе   |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate`  | Политика кеширования     |

#### Параметры ответа:
| Параметр                     | Тип значения | Пример значения         | Описание параметра                                                                  |
|------------------------------|--------------|-------------------------|-------------------------------------------------------------------------------------|
| status                       | string       | `ok`                    | Статус ответа сервера                                                               |
| server_time                  | integer      | `1710000000`            | Время ответа сервера                                                                |
| actions[0].data.data.token   | string       | `Bearer K0xGSnJTejU...` | `token` для методов `company` если используете аутентификацию через `Authorization` |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {},
    "server_time": 1710000000,
    "actions": [
        {
            "type": "authorization",
            "data": {
                "action": "set",
                "data": {
                    "unique": "1_company_authorization_token",
                    "token": "Bearer K0xGSnJTejUrRl&...dQajV2K3dwSmlnPQ=="
                }
            }
        }
    ]
}
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        | -      | Успешно                                          |
| 200        | 1002   | Пользователь не является участником пространства |
| 401        | -      | Не авторизован                                   |
| 400        | -      | Не переданы данные, переданы некорректные данные |
| 500        | -      | Сервер недоступен                                |

---

### Получение данных об аутентифицированном пользователе в пространстве

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/global/doStart`

#### Заголовки запроса:
| Заголовок                | Тип значения | Пример значения                                    | Описание                   |
|--------------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization            | string       | `Bearer <pivot_authorization_token>`               | Токен авторизации          |
| Authorization-Control    | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id           | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent               | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type             | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                   | string       | `application/json`                                 | Ожидаемый формат ответа    |
| X-Compass-Method-Version | string       | `2`                                                | Версия метода              |


#### Параметры запроса:
| Параметр                   | Тип значения | Пример значения                        | Описание                                  |
|----------------------------|--------------|----------------------------------------|-------------------------------------------|
| -                          | -            | -                                      | -                                         |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                        | Описание                 |
|-----------------|--------------|----------------------------------------|--------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`       | Формат данных в ответе   |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate`  | Политика кеширования     |

#### Параметры ответа:
| Параметр                            | Тип значения | Пример значения                                           | Описание параметра                      |
|-------------------------------------|--------------|-----------------------------------------------------------|-----------------------------------------|
| status                              | string       | `ok`                                                      | Статус ответа сервера                   |
| response.access                     | object       | `{"status": "full", "reason": ""}`                        | Информация о доступности пространства   |
| response.ws_connection_info         | object       | `{"token": "...", "url": "wss://{domain}/d1/ws?a=1&b=1"}` | Информация для подключения по WebSocket |
| response.notification_preferences   | object       | `{"is_snoozed": 0, "is_snoozed_for_group_messages": 0}`   | Настройки уведомлений                   |
| response.member_permission_list     | object       | `{...}`                                                   | Ограничения пространства                |
| response.space_uniq                 | string       | `4292132-551742`                                          | Уникальный ключ пространства            |
| response.server_time                | integer      | `1710000000`                                              | Время ответа сервера                    |
| response.has_confirmed_join_request | integer      | `0`                                                       | Есть ли принятая заявка на вступление   |
| response.max_file_size              | integer      | `2048`                                                    | Максимальный размер отправляемых файлов |
| response.type.member.member         | object       | `{...}`                                                   | Информация о пользователе               |


<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
  "status": "ok",
  "response": {
    "access": {
      "status": "full",
      "reason": ""
    },
    "ws_connection_info": {
      "token": "domino:1:788724c511cc0ce2848e07ed282fe217cef14bc4",
      "url": "wss://{domain}/d1/ws?a=1&b=1"
    },
    "notification_preferences": {
      "is_snoozed": 0,
      "is_snoozed_for_group_messages": 0,
      "snoozed_until": 0
    },
    "member_permission_list": {
      "is_download_video_enabled": 1,
      "is_repost_message_enabled": 1,
      "is_voice_message_enabled": 1,
      "is_show_company_member_enabled": 1,
      "is_set_member_profile_enabled": 1,
      "is_show_group_member_enabled": 1,
      "is_get_reaction_list_enabled": 1,
      "is_add_single_enabled": 1,
      "is_add_group_enabled": 1,
      "is_call_enabled": 1,
      "is_media_conference_enabled": 1
    },
    "space_uniq": "4292132-551742",
    "server_time": 1710000000,
    "has_confirmed_join_request": 0,
    "max_file_size": 2048,
    "type.member": {
      "logged_in": 1,
      "permissions": {
        "group_administrator": 1,
        "bot_management": 1,
        "message_delete": 1,
        "member_profile_edit": 1,
        "member_invite": 1,
        "member_kick": 1,
        "administrator_management": 1,
        "space_settings": 1,
        "administrator_statistic_infinite": 0
      },
      "member": {
        "user_id": 160004,
        "full_name": "Admin",
        "full_name_updated_at": 0,
        "mbti_type": "",
        "description": "Compass",
        "company_joined_at": 1710000000,
        "status": "",
        "role_name": "administrator",
        "type": "user",
        "badge": {
          "color_id": 3,
          "content": "Admin"
        },
        "dismissed_at": 0,
        "is_account_deleted": 0,
        "avg_screen_time": 22320,
        "total_action_count": 198,
        "avg_message_answer_time": 0,
        "extra": {},
        "avatar_color": "grass"
      },
      "is_display_push_body": 1
    }
  }
}
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        | -      | Успешно                                          |
| 500        | -      | Сервер недоступен                                |

---

# Пользователь взаимодействует с чатами

## Описание принципа работы

Этот раздел описывает API-методы, обеспечивающие взаимодействие с чатами в системе. 
Эти методы позволяют:
- получать список чатов; 
- получать информацию по чатам;
- создавать отдельные группы; 
- добавлять пользователей в группы.

Весь порядок выполнения API-методов описан в схеме `Пользователь взаимодействует с чатами`, сами API-методы описаны ниже.

## Схема "Пользователь взаимодействует с чатами"

![](https://file1.getcompass.com/files/c2/e98/a20/4c0/b24/555/c83e808b4a5d8e1e.png)

## API-методы для работы с чатами

### Получение списка диалогов пользователя для левого меню

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/conversations/getLeftMenu`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                       | Тип значения | Пример значения | Описание                                                                                      |
|--------------------------------|--------------|-----------------|-----------------------------------------------------------------------------------------------|
| filter_favorites (optional)    | integer      | `1`             | Фильтр избранных: -1 - без избранных, 0 - все, 1 - только избранные                           |
| offset (optional)              | integer      | `10`            | Смещение списка                                                                               |
| query (optional)               | string       | `Главный чат`   | Поисковый запрос                                                                              |
| filter_unblocked (optional)    | integer      | `0`             | Фильтр замьюченных чатов (0 - все, 1 - только замьюченные)                                    |
| filter_unread (optional)       | integer      | `0`             | Фильтр непрочитанных (0 - все, 1 - только непрочитанные)                                      |
| filter_single (optional)       | integer      | `0`             | Фильтр личных диалогов (-1 - группы, 0 - все, 1 - только личные)                              |
| filter_blocked_time (optional) | integer      | `0`             | Фильтр чатов с уволенными сотрудниками (0 - все, 1 - исключить уволенных более 7 дней)        |
| limit (optional)               | integer      | `100`           | Лимит количества записей (по умолчанию 200)                                                   |
| filter_owner (optional)        | integer      | `1`             | Фильтр по администраторам (0 - все чаты, 1 - только администрируемые группы и личные диалоги) |

#### Заголовки ответа:
| Заголовок      | Тип значения | Пример значения                          | Описание                 |
|----------------|--------------|------------------------------------------|--------------------------|
| Content-Type   | string       | `application/json;charset=UTF-8`         | Формат данных в ответе   |
| Cache-Control  | string       | `no-store, no-cache, must-revalidate`    | Политика кеширования     |

#### Параметры ответа:
| Параметр                | Тип значения | Пример значения   | Описание параметра           |
|-------------------------|--------------|-------------------|------------------------------|
| status                  | string       | `ok`              | Статус ответа сервера        |
| response.left_menu_list | array        | `[{...},]`        | Список элементов левого меню |
| response.has_next       | integer      | `1`               | Наличие следующей страницы   |
| server_time             | integer      | `1710000000`      | Время ответа сервера         |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
      "left_menu_list": [
        {
          "is_favorite": 1,
          "is_mentioned": 0,
          "is_hidden": 0,
          "is_leaved": 0,
          "is_muted": 0,
          "is_unread": 0,
          "is_have_notice": 0,
          "muted_until": 0,
          "unread_count": 0,
          "version": 1082366445,
          "created_at": 1710000000,
          "updated_at": 1710000000,
          "type": "notes",
          "data": {
            "name": "Заметки",
            "avatar": {
              "file_key": "pivot.KOz/QQaL4Pr3+.....+bAwme1rizWkaY3Ljqm0e7iQCntpbeJIqjs9nFY="
            }
          },
          "conversation_key": "J2XqAPkQMJzPDeGPzCjEulRqAXJ70+.........+okUBsN/hgzoFul+bRAPrASeQ9yNPWr0="
        }
      ],
      "has_next": 1
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание          |
|------------|--------|-------------------|
| 200        | -      | Успешно           |
| 401        | -      | Не авторизован    |
| 500        | -      | Сервер недоступен |

---

### Получение информации о чатах

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v2/conversations/get`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                | Тип значения | Пример значения                                   | Описание                 |
|-------------------------|--------------|---------------------------------------------------|--------------------------|
| conversation_key_list[] | string       | `J2XqAPkQMJzPDeG...oiaoosEZEoMnmJH/grfqhQltX6I=`  | Список ключей диалогов   |

#### Заголовки ответа:
| Заголовок      | Тип значения | Пример значения                       | Описание                  |
|----------------|--------------|---------------------------------------|---------------------------|
| Content-Type   | string       | `application/json;charset=UTF-8`      | Формат данных в ответе    |
| Cache-Control  | string       | `no-store, no-cache, must-revalidate` | Политика кеширования      |

#### Параметры ответа:
| Параметр                        | Тип значения | Пример значения | Описание параметра           |
|---------------------------------|--------------|-----------------|------------------------------|
| status                          | string       | `ok`            | Статус ответа сервера        |
| response.conversation_meta_list | array        | `[{...},]`      | Список мета-информации чатов |
| server_time                     | integer      | `1710000000`    | Время ответа сервера         |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
      "conversation_meta_list": [
        {
          "created_at": 1710000000,
          "total_action_count": 56,
          "messages_updated_at": 1710000000,
          "reactions_updated_at": 0,
          "threads_updated_at": 1710000000,
          "messages_updated_version": 31,
          "reactions_updated_version": 0,
          "threads_updated_version": 3,
          "type": "general",
          "users": [160004, 160005, 160006],
          "talking_hash": "f32bacbb4e8b222c650b9fca0b25446cb2663cb9",
          "data": {
            "name": "Общий чат",
            "members_count": 5,
            "owner_user_list": [160004],
            "role": "owner",
            "group_options": {
              "is_show_history_for_new_members": 1,
              "is_can_commit_worked_hours": 0
            },
            "subtype": "general",
            "description": ""
          },
          "conversation_key": "J2XqAPkQMJzPDeGPzCjEulRqAXJ70CQ9zJmjuch"
        }
      ]
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        | -      | Успешно                                          |
| 400        | -      | Не переданы данные, переданы некорректные данные |
| 401        | -      | Не авторизован                                   |
| 500        | -      | Сервер недоступен                                |

---

### Создание группы

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v2/conversations/groups/add`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                   | Тип значения | Пример значения                             | Описание                                |
|----------------------------|--------------|---------------------------------------------|-----------------------------------------|
| name                       | string       | `Тестовая группа`                           | Название группы (максимум 40 символов)  |
| avatar_file_key (optional) | string       | `company.2diPY7TDwe...Tto25fEYyG1NZu2BfcNO` | Ключ аватара группы                     |
| description (optional)     | string       | `Тут описание группы`                       | Описание группы (максимум 500 символов) |

#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                         | Описание                 |
|---------------|--------------|-----------------------------------------|--------------------------|
| Content-Type  | string       | `application/json;charset=UTF-8`        | Формат данных в ответе   |
| Cache-Control | string       | `no-store, no-cache, must-revalidate`   | Политика кеширования     |

#### Параметры ответа:
| Параметр              | Тип значения | Пример значения | Описание параметра       |
|-----------------------|--------------|-----------------|--------------------------|
| status                | string       | `ok`            | Статус ответа сервера    |
| response.conversation | object       | `{...},`        | Информация о группе      |
| server_time           | integer      | `1710000000`    | Время ответа сервера     |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "conversation": {
        "is_have_notice": 0,
        "is_favorite": 0,
        "is_muted": 0,
        "is_mentioned": 0,
        "is_hidden": 0,
        "is_unread": 0,
        "muted_until": 0,
        "unread_count": 0,
        "created_at": 1741346434,
        "updated_at": 1741346434,
        "type": "group",
        "talking_hash": "1ff8b5bf45022f17da901cc44837369ddf0127a3",
        "users": [
          160004
        ],
        "data": {
          "name": "Группа",
          "members_count": 1,
          "owner_user_list": [
            160004
          ],
          "role": "owner",
          "group_options": {
            "is_show_history_for_new_members": 1,
            "is_can_commit_worked_hours": 0,
            "need_system_message_on_dismissal": 1,
            "is_need_show_system_message_on_invite_and_join": 1,
            "is_need_show_system_message_on_leave_and_kicked": 1,
            "is_need_show_system_deleted_message": 1
          },
          "subtype": "default",
          "description": ""
        },
        "conversation_key": "J2XqAPkQMJzPD...J2chNgf1rnwbIAby0c/4g="
      }
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка  | Описание                                         |
|------------|---------|--------------------------------------------------|
| 200        | -       | Успешно                                          |
| 200        | 2219001 | В названии группы находится эмодзи               |
| 200        | 2238001 | Недостаточно прав для совершения действия        |
| 400        | -       | Не переданы данные, переданы некорректные данные |
| 401        | -       | Не авторизован                                   |
| 500        | -       | Сервер недоступен                                |
---

### Получение списка участников пространства

**Метод запроса:** `POST`   
**URL запроса:** `https://{domain}/d1/{company_id}/api/v2/member/getList`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                       | Тип значения | Пример значения | Описание                                                                      |
|--------------------------------|--------------|-----------------|-------------------------------------------------------------------------------|
| offset (optional)              | integer      | `10`            | Смещение списка                                                               |
| query (optional)               | string       | `Петр`          | Поисковый запрос                                                              |
| limit (optional)               | integer      | `100`           | Лимит количества записей (по умолчанию 200)                                   |
| filter_role[] (optional)       | string       | `member`        | member - участник, administrator - администратор, left - покинул пространство |
| filter_role[] (optional)       | string       | `guest`         | guest - гость, administrator - администратор, userbot - пользовательский бот  |


#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                     | Описание                |
|---------------|--------------|-------------------------------------|-------------------------|
| Content-Type  | string       | application/json;charset=UTF-8      |  Формат данных в ответе |
| Cache-Control | string       | no-store, no-cache, must-revalidate | Политика кеширования    |

#### Параметры ответа:
| Параметр                   | Тип значения | Пример значения                               | Описание                                            |
|----------------------------|--------------|-----------------------------------------------|-----------------------------------------------------|
| status                     | string       | `ok`                                          | Статус ответа сервера                               |
| response.member_list       | array        | `[160005, 160006]`                            | Cписок идентификаторов пользователей                |
| response.has_next          | integer      | `0`                                           | флаг 0/1 имеются ли другие результаты               |
| actions[0].data.signature  | string       | `ce96c82a801a324c161144a19482c469_1741345545` | Сигнатура                                           |
| actions[0].data.user_list  | array        | `[160005, 160006]`                            | Cписок идентификаторов пользователей, с сигнатурой  |
| server_time                | integer      | `1710000000`                                  | Время ответа сервера                                |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
{
    "status": "ok",
    "response": {
        "member_list": [
            160021,
            160007,
            160004,
            160022,
            160005
        ],
        "has_next": 0
    },
    "server_time": 1742377876,
    "actions": [
        {
            "type": "users",
            "data": {
                "user_list": [
                    160021,
                    160007,
                    160004,
                    160022,
                    160005
                ],
                "signature": "cfcf3c5ba354a87392c7b2d72755b990_1742377876"
            }
        }
    ]
}
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка   | Описание                                         |
|------------|----------|--------------------------------------------------|
| 200        | -        | Успешно                                          |
| 200        | 2238001  | Недостаточно прав для выполнения                 |
| 400        | -        | Не переданы данные, переданы некорректные данные |
| 401        | -        | Не авторизован                                   |
| 500        | -        | Сервер недоступен                                |

---

### Получение информации о пользователях

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/company/member/getBatchingList`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр          | Тип значения | Пример значения                            | Описание                           |
|-------------------|--------------|--------------------------------------------|------------------------------------|
| batch_user_list   | object       | `[{"user_list":[160007,160020]}]`          | Массив пользователей для получения |


#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                     | Описание                |
|---------------|--------------|-------------------------------------|-------------------------|
| Content-Type  | string       | application/json;charset=UTF-8      |  Формат данных в ответе |
| Cache-Control | string       | no-store, no-cache, must-revalidate | Политика кеширования    |

#### Параметры ответа:
| Параметр                         | Тип значения | Пример значения | Описание                   |
|----------------------------------|--------------|-----------------|----------------------------|
| status                           | string       | `ok`            | Статус ответа сервера      |
| response.member_list             | array        | `[{...},]`      | Информация о пользователях |
| response.member_list[].user_id   | integer      | `160007`        | Идентификатор пользователя |
| response.member_list[].full_name | string       | `Иван`          | Имя пользователя           |
| server_time                      | integer      | `1710000000`    | Время ответа сервера       |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
{
    "status": "ok",
    "response": {
        "member_list": [
            {
                "user_id": 160007,
                "full_name": "Иван",
                "full_name_updated_at": 0,
                "mbti_type": "",
                "description": "",
                "company_joined_at": 1740994697,
                "status": "",
                "role_name": "administrator",
                "type": "user",
                "badge": {
                    "color_id": 1,
                    "content": "test2"
                },
                "dismissed_at": 0,
                "is_account_deleted": 0,
                "avg_screen_time": -1,
                "total_action_count": -1,
                "avg_message_answer_time": -1,
                "extra": {},
                "avatar_color": "grass",
                "avatar": {
                    "file_key": "pivot.KOzSABk54F...BTsYxlUyDdNSfTTSrUoNPEc="
                }
            },
            {
                "user_id": 160020,
                "full_name": "Петр",
                "full_name_updated_at": 0,
                "mbti_type": "",
                "description": "",
                "company_joined_at": 1741787154,
                "status": "",
                "role_name": "guest",
                "type": "user",
                "badge": {
                    "color_id": 5,
                    "content": "Guest"
                },
                "dismissed_at": 0,
                "is_account_deleted": 0,
                "avg_screen_time": 0,
                "total_action_count": 0,
                "avg_message_answer_time": 0,
                "extra": {},
                "avatar_color": "peach"
            }
        ],
        "left_user_id_list": []
    },
    "server_time": 1742376535
}
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка   | Описание                                         |
|------------|----------|--------------------------------------------------|
| 200        | -        | Успешно                                          |
| 400        | -        | Не переданы данные, переданы некорректные данные |
| 401        | -        | Не авторизован                                   |
| 500        | -        | Сервер недоступен                                |

---

### Проверка доступности массива пользователей для приглашения в группу и их подписи

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/invites/getAllowedUsersForInvite`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр               | Тип значения | Пример значения | Описание                                               |
|------------------------|--------------|-----------------|--------------------------------------------------------|
| user_list[]            | integer      | `160005`        | Идентификатор пользователя                             |
| user_list[]            | integer      | `160006`        | Идентификатор пользователя                             |
| is_new_list (optional) | integer      | `1`             | Возвращать ли ответ в новом формате (по умолчанию = 0) |

#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                     | Описание                |
|---------------|--------------|-------------------------------------|-------------------------|
| Content-Type  | string       | application/json;charset=UTF-8      |  Формат данных в ответе |
| Cache-Control | string       | no-store, no-cache, must-revalidate | Политика кеширования    |

#### Параметры ответа:
| Параметр                                  | Тип значения | Пример значения                               | Описание                                                       |
|-------------------------------------------|--------------|-----------------------------------------------|----------------------------------------------------------------|
| status                                    | string       | `ok`                                          | Статус ответа сервера                                          |
| response.signature                        | string       | `ce96c82a801a324c161144a19482c469_1741345545` | Сигнатура                                                      |
| response.allowed_user_list                | array        | `[160005, 160006]`                            | Список доступных для приглашения пользователей                 |
| response.blocked_by_opponent_user_id_list | array        | `[]`                                          | Список идентификаторов пользователей, у которых заблокирован я |
| response.blocked_by_me_user_id_list       | array        | `[]`                                          | Список идентификаторов заблокированных мной пользователей      |
| response.disabled_user_id_list            | array        | `[]`                                          | Список идентификаторов заблокированных в системе пользователей |
| response.account_deleted_user_id_list     | array        | `[]`                                          | Список идентификаторов удаленных в приложении пользователей    |
| server_time                               | integer      | `1710000000`                                  | Время ответа сервера                                           |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "signature": "ce96c82a801a324c161144a19482c469_1741345545",
      "allowed_user_list": [160011, 160012],
      "blocked_by_opponent_user_id_list": [],
      "blocked_by_me_user_id_list": [],
      "disabled_user_id_list": [],
      "account_deleted_user_id_list": []
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                                        |
|------------|--------|-----------------------------------------------------------------|
| 200        | -      | Успешно                                                         |
| 200        | 910    | В переданном списке нет доступных для приглашения пользователей |
| 400        | -      | Не переданы данные, переданы некорректные данные                |
| 401        | -      | Не авторизован                                                  |
| 500        | -      | Сервер недоступен                                               |

---

### Добавление пользователей в группу

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v2/conversations/invites/addBatching`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                     | Описание                   |
|-----------------------|--------------|-----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`            | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                             | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`              | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`       | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8`  | Формат данных в запросе    |
| Accept                | string       | `application/json`                                  | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр          | Тип значения | Пример значения                                            | Описание                                                                      |
|-------------------|--------------|------------------------------------------------------------|-------------------------------------------------------------------------------|
| conversation_key  | string       | `J2XqAPkQMJzPDeGPzCjEulR...ntx7Wm7j6sqZtkQ3/BI1jYRlYSD3g=` | Ключ группы                                                                   |
| signature         | string       | `62889f98d7ebeb67990be25d8c27dbbb_1741345713`              | Подпись для метода (возвращаемая методом `/invites/getAllowedUsersForInvite`) |
| batch_user_list[] | integer      | `160005`                                                   | Идентификатор пользователя                                                    |
| batch_user_list[] | integer      | `160006`                                                   | Идентификатор пользователя                                                    |

#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                       | Описание                |
|---------------|--------------|---------------------------------------|-------------------------|
| Content-Type  | string       | `application/json;charset=UTF-8`      |  Формат данных в ответе |
| Cache-Control | string       | `no-store, no-cache, must-revalidate` | Политика кеширования    |

#### Параметры ответа:
| Параметр             | Тип значения | Пример значения            | Описание                          |
|----------------------|--------------|----------------------------|-----------------------------------|
| status               | string       | `ok`                       | Статус ответа сервера             |
| response.list_ok     | array        | `[{"user_id": <integer>}]` | Список приглашенных пользователей |
| server_time          | integer      | `1710000000`               | Серверное время                   |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "list_ok": [
        {
          "user_id": 160005
        }
      ],
      "list_error": []
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка  | Описание                                                                      |
|------------|---------|-------------------------------------------------------------------------------|
| 200        | -       | Успешно                                                                       |
| 200        | 2141001 | Приглашающий пользователь не участник группового диалога                      |
| 200        | 2141002 | Приглашающий пользователь не админ группового диалога                         |
| 200        | 2141003 | Все переданные пользователи из списка уволены/удалены                         |
| 200        | 2141007 | Пользователь из списка уволен/удален (отдается только в массиве `list_error`) |
| 400        | -       | Не переданы данные, переданы некорректные данные                              |
| 401        | -       | Не авторизован                                                                |
| 500        | -       | Сервер недоступен                                                             |

---

# Пользователь взаимодействует с сообщениями

## Описание принципа работы

Этот раздел описывает API-методы, обеспечивающие взаимодействие с сообщениями в чатах. 
Эти методы позволяют:
- отправлять текстовые сообщения чат; 
- отправлять медиа (файл, изображение, видео, аудио) сообщения в чат;
- получать сообщения из диалога;
- получать список файлов из диалога;
- получать информацию о файле;
- читать диалог.

Весь порядок выполнения API-методов описан в схеме `Пользователь взаимодействует с сообщениями`, сами API-методы описаны ниже.

## Схема "Пользователь взаимодействует с сообщениями"

![](https://file1.getcompass.com/files/c2/43e/9bd/285/88d/e2e/608451bec9c8a07c.png)

## API-методы для работы с сообщениями

### Отправка сообщения

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/conversations/addMessage`

#### Заголовки запроса:
| Заголовок                            | Тип значения | Пример значения                                    | Описание                                      |
|--------------------------------------|--------------|----------------------------------------------------|-----------------------------------------------|
| Long-Message-Support                 | string       | `1`                                                | Поддержка длинных сообщений                   |
| X-Compass-Method-Version             | string       | `2`                                                | Версия метода                                 |
| IS-DUPLICATE-CLIENT-MESSAGE-ID-ERROR | string       | `1`                                                | Проверка идентификатора сообщения на дубликат |
| Authorization                        | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации                             |
| Authorization-Control                | string       | `no-clear,suppress-401`                            | Управление авторизацией                       |
| X-Bm-Device-Id                       | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства                      |
| User-Agent                           | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя                    |
| Content-Type                         | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе                       |
| Accept                               | string       | `application/json`                                 | Ожидаемый формат ответа                       |

#### Параметры запроса:
| Параметр                                     | Тип значения | Пример значения                 | Описание                                 |
|----------------------------------------------|--------------|---------------------------------|------------------------------------------|
| conversation_key                             | string       | `<ключ диалога>`                | Ключ диалога                             |
| client_message_list[0][client_message_id]    | string       | `<UUID>`                        | Идентификатор сообщения клиента          |
| client_message_list[0][text]                 | string       | `Hello, this is a test message` | Текст сообщения (максимум 2000 символов) |
| client_message_list[0][order]                | integer      | `0`                             | Порядковый номер сообщения               |
| client_message_list[0][file_key] (optional)  | string       | `<ключ файла>`                  | Ключ файла                               |
| client_message_list[0][file_name] (optional) | string       | `Picture.png`                   | Название файла                           |

#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                        | Описание                 |
|---------------|--------------|----------------------------------------|--------------------------|
| Content-Type  | string       | `application/json;charset=UTF-8`       | Формат данных в ответе   |
| Cache-Control | string       | `no-store, no-cache, must-revalidate`  | Политика кеширования     |

#### Параметры ответа:
| Параметр              | Тип значения | Пример значения | Описание параметра            |
|-----------------------|--------------|-----------------|-------------------------------|
| status                | string       | `ok`            | Статус ответа сервера         |
| response.message_list | array        | `[{...},]`      | Массив отправленных сообщений |
| server_time           | integer      | `1710000000`    | Время ответа сервера          |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "message_list": [
        {
          "block_id": 1,
          "mention_user_id_list": [],
          "type": "text",
          "is_edited": 0,
          "is_archived": 0,
          "message_index": 26,
          "sender_id": 160004,
          "created_at": 1741329970,
          "allow_edit_till": 1741330570,
          "allow_delete_till": 1741330570,
          "last_message_edited": 0,
          "last_reaction_edited": 0,
          "client_message_id": "b7868646-7111-fb6c-af59-6133890c4d91",
          "text": "Hello, this is a test message",
          "platform": "electron",
          "reaction_list": [],
          "remind": {},
          "data": {},
          "additional": [],
          "message_key": "JnjdxRDDijsVvggGFpbHMDWOIroFo2...dThwWyd5UUT5eIxvF1Xb1KFFaogOm5TAdeaXbbfMtU+YMjl/",
          "conversation_key": "J2XqAPkQMJzPDeGPzCjEulRqAXJ70CQ9zJmju..../XPvtYxzm7hKbWFUvGTq+3P1Hr0bMRGs1ZZOAMp9qDFDOVX1BaDOV/fV2M="
        }
      ]
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка  | Описание                                                      |
|------------|---------|---------------------------------------------------------------|
| 200        | -       | Успешно                                                       |
| 200        | 501     | Пользователь не является участником диалога                   |
| 200        | 532     | Действие недоступно, второй пользователь покинул пространство |
| 200        | 540     | Длина сообщения больше допустимой                             |
| 200        | 541     | Передан дублированный client_message_id                       |
| 200        | 2118001 | Пользователь удалил аккаунт                                   |
| 200        | 2118002 | Включено ограничение, недостаточно прав                       |
| 400        | -       | Не переданы данные, переданы некорректные данные              |
| 401        | -       | Не авторизован                                                |
| 500        | -       | Сервер недоступен                                             |

---

### Получение сообщений из определённого диалога

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v2/conversations/feed/getMessages`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                   | Тип значения  | Пример значения  | Описание                |
|----------------------------|---------------|------------------|-------------------------|
| conversation_key           | string        | `<ключ диалога>` | Ключ диалога            |
| block_id_list[] (optional) | integer       | `0`              | Список блоков сообщений |
| block_id_list[] (optional) | integer       | `1`              | Список блоков сообщений |

#### Заголовки ответа:
| Заголовок      | Тип значения | Пример значения                       | Описание                |
|----------------|--------------|---------------------------------------|-------------------------|
| Content-Type   | string       | `application/json;charset=UTF-8`      | Формат данных в ответе  |
| Cache-Control  | string       | `no-store, no-cache, must-revalidate` | Политика кеширования    |

#### Параметры ответа:
| Параметр              | Тип значения | Пример значения | Описание параметра     |
|-----------------------|--------------|-----------------|------------------------|
| status                | string       | `ok`            |  Статус ответа сервера |
| response.message_list | array        | `[{...},]`      | Список сообщений       |
| server_time           | integer      | `1710000000`    | Время ответа сервера   |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "message_list": [
        {
          "block_id": 1,
          "mention_user_id_list": [],
          "type": "system",
          "is_edited": 0,
          "is_archived": 0,
          "message_index": 1,
          "sender_id": 0,
          "created_at": 1710000000,
          "allow_edit_till": 1710000000,
          "allow_delete_till": 1710000000,
          "last_message_edited": 0,
          "last_reaction_edited": 0,
          "client_message_id": "8649975c-d00e-44f8-8f9b-70936627afaf",
          "text": "add group",
          "reaction_list": [],
          "platform": "system",
          "remind": {},
          "data": {
            "system_message_type": "user_add_group",
            "extra": {
              "user_id": 160004,
              "group_name": "Новая группа"
            }
          },
          "additional": [],
          "message_key": "JnjdxRDDijsVvggGFpbHMhH...cE1CKQrGWrcD9C+MAnnP8n56dQnMOtNAbw==",
          "conversation_key": "J2XqAPkQMJzPDeGPzCjEulR0CQ9zJmjuch...HX2Qt4/4fmM9sVOGI9kkiPMPBNzCY="
        }
      ]
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка   | Описание                                         |
|------------|----------|--------------------------------------------------|
| 200        | -        | Успешно                                          |
| 200        | 2218001  | Пользователь не является участником чата         |
| 400        | -        | Не переданы данные, переданы некорректные данные |
| 401        | -        | Не авторизован                                   |
| 500        | -        | Сервер недоступен                                |

---

### Получение списка файлов из диалога

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v2/conversations/files/get`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                      | Тип значения | Пример значения  | Описание                                                                        |
|-------------------------------|--------------|------------------|---------------------------------------------------------------------------------|
| conversation_key              | string       | `<ключ диалога>` | Ключ диалога                                                                    |
| filter_self_only (optional)   | integer      | `1`              | Фильтр только своих файлов (1 - только свои, 0 - все)                           |
| type_list[] (optional)        | string       | `video`          | Типы файлов: `image`, `video`, `archive`, `document`, `other`, `voice`, `audio` |
| parent_type_list[] (optional) | string       | `conversation`   | Вернуть файлы только из: `thread`, `conversation`                               |
| count (optional)              | integer      | `60`             | Количество файлов в ответе, максимум 60                                         |
| below_id (optional)           | integer      | `1`              | ID последнего файла для постраничной загрузки                                   |

#### Заголовки ответа:
| Заголовок      | Тип значения | Пример значения                       | Описание                  |
|----------------|--------------|---------------------------------------|---------------------------|
| Content-Type   | string       | `application/json;charset=UTF-8`      | Формат данных в ответе    |
| Cache-Control  | string       | `no-store, no-cache, must-revalidate` | Политика кеширования      |

#### Параметры ответа:
| Параметр               | Тип значения | Пример значения | Описание параметра               |
|------------------------|--------------|-----------------|----------------------------------|
| status                 | string       | `ok`            | Статус ответа сервера            |
| response.file_list     | array        | `[{...}]`       | Список файлов с информацией      |
| response.next_below_id | integer      | `0`             | ID для следующего запроса файлов |
| server_time            | integer      | `1710000000`    | Время ответа сервера             |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "file_list": [
        {
          "id": 1,
          "file_uuid": "855725f0-a1b1-4c21-8e45-ed11da26c913",
          "file_type": "image",
          "user_id": 160004,
          "created_at": 1710000000,
          "data": {
            "parent_type": "conversation",
            "message_key": "fk0LEeTUAgvNrY+Ea71JDDHzGU7XGF9JFkAH3sa...SbveQwydnb1HnYdg0WK8M7eToHqoe+zs8fKXGjw4rbeZeE+0ZGZ9zbQ==",
            "parent_key": "J2XqAPkQMJzPDeGPzCjEulRqAXJ70CQ...IhiJTxntx/Ppd7Wm7j6sqZtkQ3/BI1jYRlYSD3g="
          },
          "file_key": "company.KOzSABk54F2f/iGQgIoRlQGlX1...ydBKEx2ql0OQdhLFciHi7XwTPhTW6Pi7Jli6wWBwSQ="
        }
      ],
      "next_below_id": 0
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка    | Описание                                         |
|------------|-----------|--------------------------------------------------|
| 200        | -         | Успешно                                          |
| 200        | 2218001   | Пользователь не является участником чата         |
| 400        | -         | Не переданы данные, переданы некорректные данные |
| 401        | -         | Не авторизован                                   |
| 500        | -         | Сервер недоступен                                |

---

### Получение URL файловой ноды для загрузки файла

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/files/getInfoForUpload`

#### Заголовки запроса:
| Заголовок                | Тип значения | Пример значения                                     | Описание                   |
|--------------------------|--------------|-----------------------------------------------------|----------------------------|
| X-Compass-Method-Version | string       | `2`                                                 | Версия метода              |
| Authorization            | string       | `Bearer <1_company_authorization_token>`            | Токен авторизации          |
| Authorization-Control    | string       | `no-clear,suppress-401`                             | Управление авторизацией    |
| X-Bm-Device-Id           | string       | `578df18f-7b88-570e-b769-f992d7e4c956`              | Идентификатор устройства   |
| User-Agent               | string       | `Compass (5.15.5) Electron darwin MacBookPro`       | Идентификатор пользователя |
| Content-Type             | string       | `application/x-www-form-urlencoded; charset=UTF-8`  | Формат данных в запросе    |
| Accept                   | string       | `application/json`                                  | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр      | Тип значения | Пример значения | Описание                                                                                                                                                                                                                                                                                                                                                 |
|---------------|--------------|-----------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| file_source   | integer      | `1`             | Источник файла: <br> 1 - Аватарка для группы/профиля <br> 2 - Отправка в диалог/тред: файл <br> 3 - Отправка в диалог/тред: картинка <br> 4 - Отправка в диалог/тред: видео <br> 5 - Отправка в диалог/тред: аудио <br> 6 - Отправка в диалог/тред: документ <br> 7 - Отправка в диалог/тред: архив <br> 8 - Отправка в диалог/тред: голосовое сообщение |

#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                          | Описание                 |
|---------------|--------------|------------------------------------------|--------------------------|
| Content-Type  | string       | `application/json;charset=UTF-8`         | Формат данных в ответе   |
| Cache-Control | string       | `no-store, no-cache, must-revalidate`    | Политика кеширования     |

#### Параметры ответа:
| Параметр       | Тип значения | Пример значения                            | Описание параметра       |
|----------------|--------------|--------------------------------------------|--------------------------|
| status         | string       | `ok`                                       | Статус ответа сервера    |
| response.url   | string       | `https://{domain}/file1/`                  | Нода для загрузки файла  |
| response.token | string       | `f38251b11093295660453d1db34ffe34f69e0f68` | Токен для загрузки файла |
| server_time    | integer      | `1710000000`                               | Время ответа сервера     |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "url": "https://{domain}/file1/",
      "token": "f38251b11093295660453d1db34ffe34f69e0f68"
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        | -      | Успешно                                          |
| 400        | -      | Не переданы данные, переданы некорректные данные |
| 401        | -      | Не авторизован                                   |
| 500        | -      | Сервер недоступен                                |

---

### Загрузка файла на файловую ноду

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/file1/api/v1/files/tryUpload`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                     | Описание                   |
|-----------------------|--------------|-----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`            | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                             | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`              | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`       | Идентификатор пользователя |
| Content-Type          | string       | `multipart/form-data; boundary=---hGD4l3RvfZSaTHYl` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                  | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр                        | Тип значения  | Пример значения                           | Описание                              |
|---------------------------------|---------------|-------------------------------------------|---------------------------------------|
| original_file_name (optional)   | string        | `Text.pdf`                                | Название файла                        |
| file                            | file (binary) | ` `                                       | Файл для загрузки                     |
| token                           | string        | `f38251b1109295662528d1db34ffe34f69e0f68` | Токен загрузки, полученный от сервера |

#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                       | Описание                  |
|---------------|--------------|---------------------------------------|---------------------------|
| Content-Type  | string       | `application/json;charset=UTF-8`      | Формат данных в ответе    |
| Cache-Control | string       | `no-store, no-cache, must-revalidate` | Политика кеширования      |

#### Параметры ответа:
| Параметр                | Тип значения | Пример значения         | Описание параметра             |
|-------------------------|--------------|-------------------------|--------------------------------|
| status                  | string       | `ok`                    | Статус ответа сервера          |
| response.file           | object       | `{...}`                 | Информация о загруженном файле |
| response.file.file_key  | string       | `company.KOzSABk54....` | Ключ файла                     |
| response.file.file_name | string       | `bot_add_file.py`       | Имя файла                      |
| server_time             | integer      | `1710000000`            | Время ответа сервера           |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "file": {
        "file_key": "company.KOzSABk54F2f/iGQgIoRlQG...ANXPHRq2bgUdx2byS6IWUIbjr1Mw7eakxROZb8ow=",
        "size_kb": 4,
        "created_at": 1741347542,
        "type": "file",
        "url": "https://{domain}/file1/files/c1/0d5/1054fdea8f1a836f.py",
        "file_name": "bot_add_file.py",
        "file_extension": "py",
        "file_hash": "169d927a09ab011fe9d684e4c34f6a4988ceeeb1",
        "data": {}
      }
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        | -      | Успешно                                          |
| 200        | 704    | Ошибка загрузки файла                            |
| 400        | -      | Не переданы данные, переданы некорректные данные |
| 401        | -      | Не авторизован                                   |
| 500        | -      | Сервер недоступен                                |

---

### Получение информации о файле

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/files/getBatching`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр          | Тип значения | Пример значения                             | Описание                                      |
|-------------------|--------------|---------------------------------------------|-----------------------------------------------|
| file_key_list[]   | string       | `company.1diPY7TDwe...Tto25fEYyG1NZu2BfcNO` | Список ключей файлов для получения информации |

#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                          | Описание                 |
|---------------|--------------|------------------------------------------|--------------------------|
| Content-Type  | string       | `application/json;charset=UTF-8`         | Формат данных в ответе   |
| Cache-Control | string       | `no-store, no-cache, must-revalidate`    | Политика кеширования     |

#### Параметры ответа:
| Параметр           | Тип значения | Пример значения | Описание параметра          |
|--------------------|--------------|-----------------|-----------------------------|
| status             | string       | `ok`            | Статус ответа сервера       |
| response.file_list | array        | `[{...},]`      | Список файлов с информацией |
| server_time        | integer      | `1710000000`    | Время ответа сервера        |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {
      "file_list": [
        {
          "size_kb": 4,
          "created_at": 1710000000,
          "type": "file",
          "url": "https://{domain}/file1/files/c1/3ab/562/f5f/e5e/1ea/24dc942751wweb70.yml",
          "file_name": "docker-compose.yml",
          "file_extension": "yml",
          "file_hash": "b1981cd46e020d33e12a115e251563a059d39576",
          "data": {},
          "file_key": "company.KOzSABk54F2f/iGQgIoRlQGlX+..."
        }
      ]
    },
    "server_time": 1710000000
  }
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        | -      | Успешно                                          |
| 400        | -      | Не переданы данные, переданы некорректные данные |
| 401        | -      | Не авторизован                                   |
| 500        | -      | Сервер недоступен                                |

---

### Пометить диалог прочитанным

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/conversations/doRead`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                                    | Описание                   |
|-----------------------|--------------|----------------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`           | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                            | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`             | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro`      | Идентификатор пользователя |
| Content-Type          | string       | `application/x-www-form-urlencoded; charset=UTF-8` | Формат данных в запросе    |
| Accept                | string       | `application/json`                                 | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр     | Тип значения | Пример значения                            | Описание                                         |
|--------------|--------------|--------------------------------------------|--------------------------------------------------|
| message_key  | string       | `JnjdxRDDijsVvg4vXc...QOI2xaIAncPQ+rqeNcO` | Идентификатор последнего прочитанного сообщения  |

#### Заголовки ответа:
| Заголовок     | Тип значения | Пример значения                          | Описание                 |
|---------------|--------------|------------------------------------------|--------------------------|
| Content-Type  | string       | `application/json;charset=UTF-8`         | Формат данных в ответе   |
| Cache-Control | string       | `no-store, no-cache, must-revalidate`    | Политика кеширования     |

#### Параметры ответа:
| Параметр     | Тип значения | Пример значения | Описание параметра          |
|--------------|--------------|-----------------|-----------------------------|
| status       | string       | `ok`            | Статус ответа сервера       |

<details>
  <summary>Пример JSON-ответа</summary>
  
  ```json
  {
    "status": "ok",
    "response": {}
}
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание                                         |
|------------|--------|--------------------------------------------------|
| 200        | -      | Успешно                                          |
| 400        | -      | Не переданы данные, переданы некорректные данные |
| 401        | -      | Не авторизован                                   |
| 500        | -      | Сервер недоступен                                |

---

# WS соединения

## Описание WS соединения

WebSocket (WS) соединения используются для обеспечения двусторонней связи между клиентом и сервером в режиме реального времени.
В данной документации рассмотрены методы установки и взаимодействия с WebSocket соединением как для общей платформы `pivot`, так и для конкретных пространств `company`.
Каждое WS соединение требует аутентификации с использованием токена и предоставляет возможность передачи сообщений в формате JSON.

## Подключение WS `pivot`

### Описание подключения WS `pivot`

Как устанавливается соединение, подключение к WS `pivot`.

**1. Получение данных.**

- `Authorization` - получаем в ответе метода `https://{domain}/pivot/api/v2/auth/tryAuthenticationToken`
- `token` и `url` - получаем в ответе метода `https://{domain}/pivot/api/v1/talking/getConnection`

**2. Установка WebSocket соединения.**

Для установки соединения нужно отправить сообщение `client.connect` на URL `wss://{domain}/pivot/ws0`.
В ответ сервер пришлет сообщение `talking.connected` или `talking.request_method_config`.
- Если сервер прислал: `talking.connected`, то подключение установлено, переходим к следующему шагу.
- Если сервер прислал: `talking.request_method_config`, то необходимо отправить `client.send_method_config`, после этого сервер пришлет `talking.connected` - значит подключение установлено, переходим к следующему шагу.

**3. Поддержка активного соединения.**

Чтобы поддерживать активное соединение между клиентом и сервером, клиент должен каждые `2,5` секунды отправлять `client.ping`. 
В ответ сервер будет присылать `talking.pong`.

Весь порядок выполнения подключения WS описан в [схеме "Аутентификация в приложении"](#схема-аутентификация-в-приложении) в блоке `Подключение к WS Pivot`, сами API-методы и WS описаны ниже.

---

### Получение данных для подключения к WS

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/pivot/api/v1/talking/getConnection`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                               | Описание                   |
|-----------------------|--------------|-----------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <pivot_authorization_token>`          | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                       | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`        | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro` | Идентификатор пользователя |
| Accept                | string       | `application/json`                            | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр | Тип значения | Пример значения | Описание |
|----------|--------------|-----------------|----------|
| -        | -            | -               | -        |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                        | Описание                  |
|-----------------|--------------|----------------------------------------|---------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`       | Формат данных в ответе    |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate`  | Политика кеширования      |

#### Параметры ответа:
| Параметр                | Тип значения | Пример значения                            | Описание             |
|-------------------------|--------------|--------------------------------------------|----------------------|
| response.token          | string       | `3018a234a7883547770261af85886368e89f083f` | Токен для соединения |
| response.url            | string       | `wss://{domain}/ws0`                       | Адрес для соединения |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
        "token": "3018a234a7883547770261af85886368e89f083f",
        "url": "wss://com-php1.apitest.team/ws0"
    }
}
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание            |
|------------|--------|---------------------|
| 200        | -      | Успешно             |
| 500        | -      | Сервер недоступен   |

---

### Установка WebSocket соединения `pivot`

**Метод запроса:** `GET`  
**URL запроса:** `wss://{domain}/pivot/ws0`

#### Заголовки запроса:
| Заголовок                | Тип значения | Пример значения | Описание                                                                                         |
|--------------------------|--------------|-----------------|--------------------------------------------------------------------------------------------------|
| Connection               | string       | `Upgrade`       | Указывает, что соединение должно быть обновлено до другого протокола (в данном случае WebSocket) |
| Upgrade                  | string       | `websocket`     | Сообщает серверу, что клиент хочет перейти на протокол WebSocket                                 |
| Sec-WebSocket-Version    | string       | `13`            | Указывает версию WebSocket-протокола                                                             |
| Sec-WebSocket-Key        | string       | `<key>`         | Уникальный ключ, закодированный в Base64, генерируемый клиентом для подтверждения соединения     |


#### Параметры запроса:
| Параметр | Тип значения | Пример значения | Описание |
|----------|--------------|-----------------|----------|
| -        | -            | -               | -        |

#### Заголовки ответа:
| Заголовок            | Тип значения | Пример значения | Описание                                                |
|----------------------|--------------|-----------------|---------------------------------------------------------|
| Connection           | string       | `Upgrade`       | Указывает, что соединение должно быть обновлено.        |
| Upgrade              | string       | `websocket`     | Указывает, что используется протокол WebSocket.         |
| Sec-WebSocket-Accept | string       | `<key>`         | Хэш-код, подтверждающий установку WebSocket-соединения. |

#### Параметры ответа:
| Параметр | Тип значения | Пример значения | Описание |
|----------|--------------|-----------------|----------|
| -        | -            | -               | -        |

---

### Инициирование подключения клиента к WebSocket `pivot`

**WS:** `client.connect`   
**URL запроса:** `wss://{domain}/pivot/ws0`  
**Отправитель:** `Клиент`  
**Получатель:** `Сервер, отправляет в ответ talking.connected`

#### Message:
| Ключи WS-сообщения         | Тип значения | Пример значения                            | Описание                                                               |
|----------------------------|--------------|--------------------------------------------|------------------------------------------------------------------------|
| ws_method                  | string       | `client.connect`                           | WS метод                                                               |
| ws_data.token              | string       | `pivot:bbcb0f132e1ba3e...`                 | Токен для подключения                                                  |
| ws_data.user_id            | integer      | `66`                                       | ID пользователя который пытается подключиться                          |
| ws_data.platform           | string       | `electron`                                 | Платформа устройства                                                   |
| ws_data.device             | string       | `darwin`                                   | Наименование устройства                                                |
| ws_data.app_version        | string       | `5.12.14`                                  | Версия приложения                                                      |
| ws_data.method_config_hash | string       | `7d40e8a8b911a5af4f0e0334aa276877e878de18` | Хэш-сумма от содержимого конфигурации поддерживаемых версий ws событий |
| ws_data.pivot_session      | string       | `Bearer ZEpEVkFxaXVYS..`                   | pivot-сессия пользователя                                              |

<details>
  <summary>Пример WS-cообщения</summary>

  ```json
  {
    "version": 1,
    "ws_data": {
        "app_version": "5.12.14",
        "device": "darwin",
        "method_config_hash": "7d40e8a8b911a5a...",
        "pivot_session": "Bearer ZEpEVkFxaXVYS...",
        "platform": "electron",
        "token": "pivot:bbcb0f132e1ba3e...",
        "user_id": 66
    },
    "ws_method": "client.connect"
  }
  ```
</details>

---

### Запрос на конфигурацию с поддерживаемыми методами `pivot`

**WS:** `talking.request_method_config`  
**URL запроса:** `wss://{domain}/pivot/ws0`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент, может получить в ответ на client.connect`  

#### Message:
| Ключи WS-сообщения | Тип значения | Пример значения                        | Описание                    |
|--------------------|--------------|----------------------------------------|-----------------------------|
| ws_method          | string       | `talking.request_method_config`        | WS метод                    |
| ws_unique_id       | string       | `0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e` | Уникальный идентификатор WS |
| server_time        | integer      | `1741769709`                           | Время сервера               |
| ws_data            | object       | `{...}`                                | Тело ws (пустое)            |

<details>
  <summary>Пример WS-cообщения</summary>

  ```json
  {
    "ws_method": "talking.request_method_config",
    "ws_method_version": 1,
    "ws_data": {},
    "ws_unique_id": "0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e",
    "server_time": 1741769709
}
  ```
</details>

---

### Отправка конфигурации с поддерживаемыми версиями ws `pivot`

**WS:** `client.send_method_config`  
**URL запроса:** `wss://{domain}/pivot/ws0`  
**Отправитель:** `Клиент`  
**Получатель:** `Сервер`  

#### Message:
| Ключи WS-сообщения         | Тип значения | Пример значения                                   | Описание                        |
|----------------------------|--------------|---------------------------------------------------|---------------------------------|
| ws_method                  | string       | `client.send_method_config`                       | WS метод                        |
| ws_data.method_config      | object       | `{'action.conversation_message_received':1, ...}` | JSON-строка `method_config`     |
| ws_data.method_config_hash | string       | `1416c043f2a035e286fef23445ae6cb5fd4506dd`        | Хэш-сумма (sha1) от JSON-строки |

JSON-строка `method_config` = {"action.conversation_message_received":1,"event.conversation_added":1,"event.conversation_group_user_joined":1,"event.conversation_invite_status_changed":1,"event.conversation_left_menu_updated":1,"event.conversation_lifted_up":1,"event.conversation_read":1,"talking.connected":1,"talking.pong":1,"event.user_company.user_join_company":1,"event.member.menu.new_notification":1}

<details>
  <summary>Пример WS-cообщения</summary>

  ```json
  {
     "version": 1,
     "ws_method": "client.send_method_config",
     "ws_data": {
          "method_config": "{'action.conversation_message_received': 1, ...}",
          "method_config_hash": "1416c043f2a035e286fef23445ae6cb5fd4506dd"
     }
  }
  ```
</details>

---

### Подтверждение успешного подключения к WebSocket `pivot`

**WS:** `talking.connected`  
**URL запроса:** `wss://{domain}/pivot/ws0`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент, отправивший запрос client.connect.`  

#### Message:
| Ключи WS-сообщения  | Тип значения | Пример значения                        | Описание                      |
|---------------------|--------------|----------------------------------------|-------------------------------|
| ws_method           | string       | `talking.connected`                    | WS метод                      |
| ws_data.server_time | integer      | `1547702221`                           | Время сервера                 |
| ws_unique_id        | string       | `b96b4e79-c286-4c03-9472-8ff265892654` | Уникальный идентификатор WS   |

<details>
  <summary>Пример WS-cообщения</summary>

  ```json
  {
  "ws_method": "talking.connected",
  "ws_data": {
    "server_time": 1547702221
  },
  "ws_unique_id": "b96b4e79-c286-4c03-9472-8ff265892654"
}
  ```
</details>

---

### Ping-сообщение от клиента (синхронизация)

**WS:** `client.ping`  
**URL запроса:** `wss://{domain}/pivot/ws0`  
**Отправитель:** `Клиент`  
**Получатель:** `Сервер, отправляет в ответ talking.pong`  

#### Message:
| Ключи WS-сообщения | Тип значения | Пример значения                        | Описание                    |
|--------------------|--------------|----------------------------------------|-----------------------------|
| ws_method          | string       | `client.ping`                          | WS метод                    |
| ws_data.uid        | string       | `b96b4e79-c286-4c03-9472-8ff265892654` | Уникальный идентификатор    |
| ws_unique_id       | string       | `0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e` | Уникальный идентификатор WS |

<details>
  <summary>Пример WS-cообщения</summary>

  ```json
  {
    "ws_method": "client.ping",
    "ws_data": {
        "uid": "b96b4e79-c286-4c03-9472-8ff265892654"
    },
    "ws_unique_id": "0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e"
  }
  ```
</details>

---

### Ответ сервера на Ping (Pong-сообщение)

**WS:** `talking.pong`  
**URL запроса:** `wss://{domain}/pivot/ws0`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент, отправивший запрос client.ping`  

#### Message:
| Ключи WS-сообщения | Тип значения | Пример значения                         | Описание                             |
|--------------------|--------------|-----------------------------------------|--------------------------------------|
| ws_method          | string       | `talking.pong`                          | WS метод                             |
| ws_data.uid        | string       | `b96b4e79-c286-4c03-9472-8ff265892654`  | ID отправленный в методе client.ping |
| ws_unique_id       | string       | `0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e`  | Уникальный идентификатор WS          |

<details>
  <summary>Пример WS-cообщения</summary>

  ```json
  {
    "ws_method": "talking.pong",
    "ws_data": {
        "uid": "b96b4e79-c286-4c03-9472-8ff265892654"
    },
    "ws_unique_id": "0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e"
  }
  ```
</details>

---

## Подключение WS `company`

### Описание подключения WS `company`

Как устанавливается соединение, подключение к WS `company`.

**1. Получение данных.**

- `Authorization` - получаем в ответе метода `https://{domain}/d1/{company_id}/api/v1/auth/tryLogin`
- `token` и `url` - получаем в ответе метода `https://{domain}/d1/{company_id}/api/v1/talking/getConnection`

**2. Установка WebSocket соединения.**

Для установки соединения нужно отправить сообщение `client.connect` на URL `wss://{domain}/d1/ws?a={company_id}&b={company_id}`. 
В ответ сервер пришлет сообщение `talking.connected` или `talking.request_method_config`.
- Если сервер прислал: `talking.connected`, то подключение установлено, в ответ мы отправляем `client.ack` и переходим к следующему шагу.
- Если сервер прислал: `talking.request_method_config`, то необходимо отправить `client.send_method_config`, после этого сервер пришлет `talking.connected` - значит подключение установлено, в ответ мы отправляем `client.ack` и переходим к следующему шагу.

**3. Поддержка активного соединения.**

Чтобы поддерживать активное соединение между клиентом и сервером, клиент должен каждые `2,5` секунды отправлять `client.ping`. 
В ответ сервер будет присылать `talking.pong`, после получения сообщения, клиент должен отправить `client.ack`.

Весь порядок выполнения подключения WS описан в схеме `Аутентификация в приложении` в блоке `Подключение к WS Company`, сами API-методы и WS описаны ниже.

---

### Получение данных для подключения к WS `company`

**Метод запроса:** `POST`  
**URL запроса:** `https://{domain}/d1/{company_id}/api/v1/talking/getConnection`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения                               | Описание                   |
|-----------------------|--------------|-----------------------------------------------|----------------------------|
| Authorization         | string       | `Bearer <1_company_authorization_token>`      | Токен авторизации          |
| Authorization-Control | string       | `no-clear,suppress-401`                       | Управление авторизацией    |
| X-Bm-Device-Id        | string       | `578df18f-7b88-570e-b769-f992d7e4c956`        | Идентификатор устройства   |
| User-Agent            | string       | `Compass (5.15.5) Electron darwin MacBookPro` | Идентификатор пользователя |
| Accept                | string       | `application/json`                            | Ожидаемый формат ответа    |

#### Параметры запроса:
| Параметр | Тип значения | Пример значения | Описание |
|----------|--------------|-----------------|----------|
| -        | -            | -               | -        |

#### Заголовки ответа:
| Заголовок       | Тип значения | Пример значения                        | Описание                  |
|-----------------|--------------|----------------------------------------|---------------------------|
| Content-Type    | string       | `application/json;charset=UTF-8`       | Формат данных в ответе    |
| Cache-Control   | string       | `no-store, no-cache, must-revalidate`  | Политика кеширования      |

#### Параметры ответа:
| Параметр                 | Тип значения | Пример значения                                                 | Описание             |
|--------------------------|--------------|-----------------------------------------------------------------|----------------------|
| response.token           | string       | `485d5e8be0a001f4e8b3de1806fed2b167ed72ef69286b3cf1735d4dd9e2d` | Токен для соединения |
| response.url             | string       | `wss://{domain}/d1/ws?a={company_id}&b={company_id}`            | Адрес для соединения |

<details>
  <summary>Пример JSON-ответа</summary>

  ```json
  {
    "status": "ok",
    "response": {
        "token": "485d5e8be0a001f4e8b3de1806fed2b167ed72ef69286b3cf1735d4dd9e2d",
        "url": "wss://{domain}/d1/ws?a=1&b=1"
    }
}
  ```
</details>

#### Коды ответа и описание:
| Код ответа | Ошибка | Описание            |
|------------|--------|---------------------|
| 200        | -      | Успешно             |
| 500        | -      | Сервер недоступен   |

---

### Установка WebSocket-соединения с `company`

**Метод запроса:** `GET`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`

#### Заголовки запроса:
| Заголовок             | Тип значения | Пример значения | Описание                                                                                         |
|-----------------------|--------------|-----------------|--------------------------------------------------------------------------------------------------|
| Connection            | string       | `Upgrade`       | Указывает, что соединение должно быть обновлено до другого протокола (в данном случае WebSocket) |
| Upgrade               | string       | `websocket`     | Сообщает серверу, что клиент хочет перейти на протокол WebSocket                                 |
| Sec-WebSocket-Version | string       | `13`            | Указывает версию WebSocket-протокола                                                             |
| Sec-WebSocket-Key     | string       | `<key>`         | Уникальный ключ, закодированный в Base64, генерируемый клиентом для подтверждения соединения     |

#### Параметры запроса:
| Параметр | Тип значения | Пример значения | Описание |
|----------|--------------|-----------------|----------|
| -        | -            | -               | -        |

#### Заголовки ответа:
| Заголовок            | Тип значения | Пример значения | Описание                                                |
|----------------------|--------------|-----------------|---------------------------------------------------------|
| Connection           | string       | `Upgrade`       | Указывает, что соединение должно быть обновлено.        |
| Upgrade              | string       | `websocket`     | Указывает, что используется протокол WebSocket.         |
| Sec-WebSocket-Accept | string       | `<key>`         | Хэш-код, подтверждающий установку WebSocket-соединения. |

#### Параметры ответа:
| Параметр | Тип значения | Пример значения | Описание |
|----------|--------------|-----------------|----------|
| -        | -            | -               | -        |

---

### Инициирование подключения клиента к WebSocket `company`

**WS:** `client.connect`   
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Клиент`  
**Получатель:** `Сервер`  

#### Message:
| Ключи WS-сообщения         | Тип значения | Пример значения            | Описание                                                               |
|----------------------------|--------------|----------------------------|------------------------------------------------------------------------|
| ws_data.token              | string       | `pivot:bbcb0f132e1ba3e...` | Токен для подключения                                                  |
| ws_data.user_id            | integer      | `66`                       | ID пользователя который пытается подключиться                          |
| ws_data.platform           | string       | `electron`                 | Платформа устройства                                                   |
| ws_data.device             | string       | `darwin`                   | Наименование устройства                                                |
| ws_data.app_version        | string       | `5.12.14`                  | Версия приложения                                                      |
| ws_data.method_config_hash | string       | `7d40e8a8b911a5a...`       | Хэш-сумма от содержимого конфигурации поддерживаемых версий ws событий |
| ws_method                  | string       | `client.connect`           | WS метод                                                               |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "version": 1,
    "ws_data": {
        "app_version": "5.12.14",
        "device": "darwin",
        "method_config_hash": "7d40e8a8b911a5a...",
        "platform": "electron",
        "token": "pivot:bbcb0f132e1ba3e...",
        "user_id": 66
    },
    "ws_method": "client.connect"
  }
  ```
</details>

---

### Запрос на конфигурацию с поддерживаемыми методами `company`

**WS:** `talking.request_method_config`   
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент, может получить в ответ на client.connect`. 

#### Message:
| Ключи WS-сообщения | Тип значения | Пример значения                        | Описание                    |
|--------------------|--------------|----------------------------------------|-----------------------------|
| ws_unique_id       | string       | `0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e` | Уникальный идентификатор WS |
| server_time        | integer      | `1741769709`                           | Время сервера               |
| ws_data            | object       | `{...}`                                | Тело ws (пустое)            |
| ws_method          | string       | `talking.request_method_config`        | WS метод                    |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "talking.request_method_config",
    "ws_method_version": 1,
    "ws_data": {},
    "ws_unique_id": "0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e",
    "server_time": 1741769709
}
  ```
</details>

---

### Отправка конфига с поддерживаемыми версиями ws `company`

**WS:** `client.send_method_config`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Клиент`  
**Получатель:** `Сервер`. 

#### Message:
| Ключи WS-сообщения         | Тип значения | Пример значения                                   | Описание                        |
|----------------------------|--------------|---------------------------------------------------|---------------------------------|
| ws_data.method_config      | object       | `{'action.conversation_message_received':1, ...}` | JSON-строка `method_config`     |
| ws_data.method_config_hash | string       | `1416c043f2a035e286fef23445ae6cb5fd4506dd`        | Хэш-сумма (sha1) от JSON-строки |
| ws_method                  | string       | `client.send_method_config`                       | WS метод                        |

Полная JSON-строка для параметра `method_config`
```json
  {"action.conversation_message_received":1,"event.conversation_added":1,"event.conversation_group_user_joined":1,"event.conversation_invite_status_changed":1,"event.conversation_left_menu_updated":1,"event.conversation_lifted_up":1,"event.conversation_read":1,"talking.connected":1,"talking.pong":1,"event.user_company.user_join_company":1,"event.member.menu.new_notification":1}
```

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
     "version": 1,
     "ws_method": "client.send_method_config",
     "ws_data": {
          "method_config": "{'action.conversation_message_received':1, ...}",
          "method_config_hash": "1416c043f2a035e286fef23445ae6cb5fd4506dd"
     }
  }
  ```
</details>

### Подтверждение успешного подключения к WebSocket `company`

**WS:** `talking.connected`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент, отправивший запрос client.connect.`  

#### Message:
| Ключи WS-сообщения  | Тип значения | Пример значения                          | Описание                    |
|---------------------|--------------|------------------------------------------|-----------------------------|
| ws_data.server_time | integer      | `1547702221`                             | Время сервера               |
| ws_unique_id        | string       | `0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e`   | Уникальный идентификатор WS |
| ws_method           | string       | `talking.connected`                      | WS метод                    |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
  "ws_method": "talking.connected",
  "ws_data": {
    "server_time": 1547702221
  },
  "ws_unique_id": "0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e"
}
  ```
</details>

---

### Ping-сообщение от клиента (синхронизация)

**WS:** `client.ping`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Клиент`  
**Получатель:** `Сервер, отправляет в ответ talking.pong`  

#### Message:
| Ключи WS-сообщения | Тип значения | Пример значения                        | Описание                    |
|--------------------|--------------|----------------------------------------|-----------------------------|
| ws_data.uid        | string       | `b96b4e79-c286-4c03-9472-8ff265892654` | Уникальный идентификатор    |
| ws_unique_id       | string       | `0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e` | Уникальный идентификатор WS |
| ws_method          | string       | `client.ping`                         | WS метод                    |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "client.ping",
    "ws_data": {
        "uid": "b96b4e79-c286-4c03-9472-8ff265892654"
    },
    "ws_unique_id": "0ba1d4f2-94ff-4a8d-ff8c-16701c191b0e"
  }
  ```
</details>

---

### Ответ сервера на Ping (Pong-сообщение)

**WS:** `talking.pong`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент, отправивший запрос client.ping`  

#### Message:
| Ключи WS-сообщения | Тип значения | Пример значения                        | Описание                                  |
|--------------------|--------------|----------------------------------------|-------------------------------------------|
| ws_data.uid        | string       | `b96b4e79-c286-4c03-9472-8ff265892654` | `uid` отправленный в методе `client.ping` |
| ws_unique_id       | string       | `042b8bfa-e295-1807-8b6f-f844c1dc1227` | Уникальный идентификатор WS               |
| ws_method          | string       | `talking.pong`                         | WS метод                                  |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "talking.pong",
    "ws_data": {
        "uid": "b96b4e79-c286-4c03-9472-8ff265892654"
    },
    "ws_unique_id": "042b8bfa-e295-1807-8b6f-f844c1dc1227"
  }
  ```
</details>

---

### Отправка подтверждения клиентом, что WS получено

**WS:** `client.ack`   
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Клиент`  
**Получатель:** `Сервер`  

#### Message:
| Ключи WS-сообщения   | Тип значения | Пример значения                        | Описание                                                                  |
|----------------------|--------------|----------------------------------------|---------------------------------------------------------------------------|
| ws_data.ws_unique_id | string       | `042b8bfa-e295-1807-8b6f-f844c1dc1227` | `ws_unique_id` полученный в каком либо WS методе, например `talking.pong` |
| ws_method            | string       | `client.ack`                           | WS метод                                                                  |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "client.ack",
    "ws_data":   {
        "ws_unique_id": "042b8bfa-e295-1807-8b6f-f844c1dc1227"
    }
  }
  ```
</details>

---

## WebSocket взаимодействия с пространством и пользователями `company`

### Описание WS `company`

Все WS описанные в текущем блоке, отправляются с сервера к клиенту. 
Момент получения их с сервера, можно посмотреть в схемах: 
- [Аутентификация на сайте](#схема-аутентификация-на-сайте);
- [Пользователь взаимодействует с чатами](#схема-пользователь-взаимодействует-с-чатами);
- [Пользователь взаимодействует с сообщениями](#схема-пользователь-взаимодействует-с-сообщениями).

---

### Информация о новом участнике пространства

**WS:** `event.user_company.user_join_company`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиенты (все участники пространства)`  

#### Message:
| Ключи WS-сообщения | Тип значения | Пример значения                           | Описание                                                                 |
|--------------------|--------------|-------------------------------------------|--------------------------------------------------------------------------|
| ws_data            | {}           | `{....}`                                  | `user_id` нового участника и информация о количестве участников и гостей |
| ws_unique_id       | string       | `8713a6d2-0b0a-a60d-bafe-279ce56ee424`    | Уникальный идентификатор WS                                              |
| ws_method          | string       | `event.user_company.user_join_company`    | WS метод                                                                 |



<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "event.user_company.user_join_company",
    "ws_data": {
        "user_id": 13,
        "member_count": 666,
        "guest_count": 333
    },
    "ws_unique_id": "8713a6d2-0b0a-a60d-bafe-279ce56ee424",
    "ws_users": [
    ],
    "server_time": 1651759995
  }
  ```
</details>

---

### Создание диалога

**WS:** `event.conversation_added`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент (с которым создается диалог)`  

#### Message:
| Ключи WS-сообщения       | Тип значения | Пример значения                        | Описание                    |
|--------------------------|--------------|----------------------------------------|-----------------------------|
| ws_data.conversation_key | {}           | `3brLYUVlCEbNg6A0m...`                 | Ключ диалога                |
| ws_unique_id             | string       | `8713a6d2-0b0a-a60d-bafe-279ce56ee424` | Уникальный идентификатор WS |
| ws_method                | string       | `event.conversation_added`             | WS метод                    |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "event.conversation_added",
    "ws_data": {
        "conversation_key": "3brLYUVlCEbNg6A0m..."
    },
    "ws_unique_id": "8713a6d2-0b0a-a60d-bafe-279ce56ee424",
    "ws_users": {},    
    "server_time": 1651759995
}
  ```
</details>

---

### Вступление пользователя в группу

**WS:** `event.conversation_group_user_joined`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент (все участники диалога)`  

#### Message:
| Ключи WS-сообщения       | Тип значения | Пример значения                            | Описание                                                                                                                      |
|--------------------------|--------------|--------------------------------------------|-------------------------------------------------------------------------------------------------------------------------------|
| ws_data.conversation_key | string       | `3brLYUVlCEbNg6A0m...`                     | Ключ диалога                                                                                                                  |
| ws_data.user_id          | integer      | `6`                                        | Идентификатор вступившего пользователя                                                                                        |
| ws_data.role             | string       | `member`                                   | Роль пользователя в группе (сразу после вступления, имеет статусы "member" - участник группы, "owner" - администратор группы) |
| ws_data.users            | array        | `[1, 6]`                                   | Обновленный список участников диалога                                                                                         |
| ws_users                 | object       | `{...}`                                    | Объект пользователя                                                                                                           |
| ws_unique_id             | string       | `8713a6d2-0b0a-a60d-bafe-279ce56ee424`     | Уникальный идентификатор WS                                                                                                   |
| ws_method                | string       | `event.conversation_group_user_joined`     | WS метод                                                                                                                      |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
{
  "ws_method": "event.conversation_group_user_joined",
  "ws_data": {
    "conversation_key": "3brLYUVlCEbNg6A0m6W2X3534ewRsjdf3umxQAQG5VxW8+s/lCr5TdXSXPnfXfAO4zubfvHGfsmK6XVG838HEey63bnVPraMIsrDUfG8CxRwmOMarFbsjb6oGwOfirIFzKup2bv9UvBX2cVeuQpLW3WY0mATiz2mFWi//6BTpgs=",
    "role": "member",
    "talking_hash": "f09a0c05b10f168e158a9cb81fc5aa348c5cffcf",
    "user_id": 6,
    "users": [
      1,
      6
    ]
  },
  "ws_unique_id": "8713a6d2-0b0a-a60d-bafe-279ce56ee424",
  "ws_users": {
    "signature": "f3846a62640488a8232b0f62ed877e1a_1629282498",
    "user_list": [
      1,
      6
    ]
  },
    "server_time": 1651759995
}
  ```
</details>

---

### Принятие приглашения в группу

**WS:** `event.conversation_invite_status_changed`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент (пригласивший и приглашаемый участники)`  

#### Message:
| Ключи WS-сообщения       | Тип значения | Пример значения                               | Описание                      |
|--------------------------|--------------|-----------------------------------------------|-------------------------------|
| ws_data.conversation_key | string       | `3brLYUVlCEbNg6A0m...`                        | Ключ диалога                  |
| ws_data.invite_key       | string       | `2rUSDOPSANg6m...`                            | Ключ приглашения              |
| ws_data.invite_user_id   | string       | `3brLYUVlCEbNg6A0m...`                        | ID приглашаемого пользователя |
| ws_data.status           | string       | `accepted`                                    | Статус ответа на приглашение  |
| ws_unique_id             | string       | `8713a6d2-0b0a-a60d-bafe-279ce56ee424`        | Уникальный идентификатор WS   |
| ws_method                | string       | `event.conversation_invite_status_changed`    | WS метод                      |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "event.conversation_invite_status_changed",
    "ws_data": {
        "conversation_key": "3brLYUVlCEbNg6A0m...",
        "invite_key": "2rUSDOPSANg6m...",
        "invite_user_id": 13,
        "status": "accepted"
    },
    "ws_unique_id": "daeac4a8-dbfd-0f00-0ce4-0d34e2f7c770",
    "ws_users": [],
    "server_time": 1651759995
  }
  ```
</details>

---

### Обновление диалога левого меню

**WS:** `event.conversation_left_menu_updated`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент (участник чей диалог изменился)`  

#### Message:
| Ключи WS-сообщения | Тип значения | Пример значения                           | Описание                    |
|--------------------|--------------|-------------------------------------------|-----------------------------|
| ws_data.left_menu  | object       | `{...}`                                   | Информация о диалоге        |
| ws_unique_id       | string       | `8713a6d2-0b0a-a60d-bafe-279ce56ee424`    | Уникальный идентификатор WS |
| ws_method          | string       | `event.conversation_left_menu_updated`    | WS метод                    |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "event.conversation_left_menu_updated",
    "ws_data": {
        "left_menu": {
            "is_favorite": 0,
            "is_mentioned": 0,
            "is_muted": 0,
            "is_hidden": 0,
            "is_have_notice": 1,
            "is_unread": 0,
            "muted_until": 0,
            "unread_count": 3,
            "created_at": 1632661848,
            "updated_at": 1632661848,
            "type": "group",
            "data": {
                "name": "Kot",
                "description": "",
                "members_count": 2,
                "role": "member",
                "subtype": "default"
            },
            "conversation_key": "3brLYUVlCEbNg6A0m6W2...",
            "last_read": {
                "message_key": "JnjdxRDDijsVvggGFpbHMDWO9vxSL0XT6T0aes"
            },
            "last_message": {
                "message_key": "JnjdxRDDijsVvggGFpbHMDWO9vxSL0XT6T0aes",
                "invite_type": "single_invite_to_group",
                "message_index": 16,
                "receiver_id": 0,
                "sender_id": 160007,
                "text": "",
                "type": "invite"
            }
        }
    },
    "ws_unique_id": "daeac4a8-dbfd-0f00-0ce4-0d34e2f7c770",
    "ws_users": {},
    "server_time": 1651759995
}
  ```
</details>

---

### Поднятие диалога вверх

**WS:** `event.conversation_lifted_up`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент (участник поднявший диалог, например: отправка сообщения)`  

#### Message:
| Ключи WS-сообщения       | Тип значения | Пример значения                        | Описание                    |
|--------------------------|--------------|----------------------------------------|-----------------------------|
| ws_data.conversation_key | string       | `3brLYUVlCEbNg6A0m...`                 | Ключ диалога                |
| ws_data.updated_at       | integer      | `1632664827`                           | Время поднятия диалога      |
| ws_unique_id             | string       | `8713a6d2-0b0a-a60d-bafe-279ce56ee424` | Уникальный идентификатор WS |
| ws_method                | string       | `event.conversation_lifted_up`         | WS метод                    |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "event.conversation_lifted_up",
    "ws_data": {
        "conversation_key": "3brLYUVlCEbNg6A0m...",
        "updated_at": 1632664827
    },
    "ws_unique_id": "8713a6d2-0b0a-a60d-bafe-279ce56ee424",
    "ws_users": [],
    "server_time": 1651759995
}
  ```
</details>

---

### Диалог помечен как прочтенный

**WS:** `event.conversation_read`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент (участник прочитавший диалог)`  

#### Message:
| Ключи WS-сообщения                 | Тип значения | Пример значения                        | Описание                                   |
|------------------------------------|--------------|----------------------------------------|--------------------------------------------|
| ws_data.conversation_key           | string       | `3brLYUVlCEbNg6A0m...`                 | Ключ диалога                               |
| ws_data.last_read                  | object       | `{...}`                                | Ключ последнего прочитанного сообщения     |
| ws_data.left_menu                  | object       | `{...}`                                | Информация о диалоге                       |
| ws_data.messages_unread_count      | integer      | `666`                                  | количество непрочитанных сообщений в чатах |
| ws_data.conversations_unread_count | integer      | `13`                                   | Количество непрочитанных чатов             |
| ws_unique_id                       | string       | `8713a6d2-0b0a-a60d-bafe-279ce56ee424` | Уникальный идентификатор WS                |
| ws_method                          | string       | `event.conversation_read`              | WS метод                                   |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "event.conversation_read",
    "ws_data": {
        "conversation_key": "3brLYUVlCEbNg6A0m6W2X...",
        "last_read": {
            "message_key": "oDT9FLRWjDOX0+4smgkCn8f..."
        },
        "left_menu": {
            "conversation_key": "3brLYUVlCEbNg6A0m6W2X2zk...",
            "created_at": 1641525903,
            "data": {
                "description": "",
                "members_count": 2,
                "name": "Тестовая группа Котиков",
                "role": "member",
                "subtype": "default"
            },
            "is_favorite": 0,
            "is_have_notice": 0,
            "is_hidden": 0,
            "is_leaved": 0,
            "is_mentioned": 0,
            "is_muted": 0,
            "is_unread": 0,
            "last_message": {
                "additional_type": "",
                "message_index": 2,
                "message_key": "oDT9FLRWjDOX0+4smgkCn8fA...",
                "receiver_id": 0,
                "sender_id": 1,
                "text": "Мяу, бродяги!",
                "type": "text"
            },
            "last_read": {
                "message_key": "oDT9FLRWjDOX0+4smgkCn8fA..."
            },
            "muted_until": 0,
            "type": "group",
            "unread_count": 0,
            "updated_at": 1641525903,
            "version": 84939038
        },
        "messages_unread_count": 666,
        "conversations_unread_count": 13
    },
    "ws_unique_id": "b96b4e79-c286-4c03-9472-8ff265892654",
    "server_time": 1651759995
  }
  ```
</details>

---

### Получение списка сообщений диалога

**WS:** `action.conversation_message_list_received`  
**URL запроса:** `wss://{domain}/d1/ws?a={company_id}&b={company_id}`  
**Отправитель:** `Сервер`  
**Получатель:** `Клиент (участник диалога)`  

#### Message:
| Ключи WS-сообщения               | Тип значения | Пример значения                             | Описание                                |
|----------------------------------|--------------|---------------------------------------------|-----------------------------------------|
| ws_data.message_list             | array        | `[{...}]`                                   | Информация о сообщении                  |
| ws_data.messages_updated_version | integer      | `3`                                         | Версия обновления сообщений в диалоге   |
| ws_unique_id                     | string       | `8713a6d2-0b0a-a60d-bafe-279ce56ee424`      | Уникальный идентификатор WS             |
| ws_method                        | string       | `action.conversation_message_list_received` | WS метод                                |

<details>
  <summary>Пример WS-сообщения</summary>

  ```json
  {
    "ws_method": "action.conversation_message_list_received",
    "ws_data": {
        "message_list": [
            {
                "additional": [],
                "allow_delete_till": 1687428006,
                "allow_edit_till": 1687428006,
                "block_id": 1,
                "client_message_id": "2094ddc8-d2fe-4b67-a998-3d18a1ca753d",
                "conversation_key": "3y3bUt8BLxnTICyCfhYrsM8FvaNPx7...",
                "created_at": 1687427406,
                "data": [],
                "is_archived": 0,
                "is_edited": 0,
                "last_message_edited": 0,
                "last_reaction_edited": 0,
                "mention_user_id_list": [],
                "message_index": 3,
                "message_key": "RWH09HJb102TBjx4hrEQ...",
                "platform": "android",
                "reaction_list": [],
                "remind": [],
                "sender_id": 1,
                "text": "Dimitte et obliviscere",
                "type": "text"
            }
        ],
        "messages_updated_version": 3
    },
    "ws_unique_id": "8713a6d2-0b0a-a60d-bafe-279ce56ee424",
    "ws_users": {},
    "server_time": 1651759995
}
  ```
</details>

---
