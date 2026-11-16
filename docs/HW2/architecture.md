# Архитектура ПОС

Учебная Ports and Adapters. Один курс представлен агрегатом Gradebook.
Стрелки ниже показывают зависимости кода: внешний слой зависит от внутреннего.

```mermaid
flowchart TB
    Main["main / Boost.DI\ncomposition root"] --> UI["ConsoleApp\nконсольный адаптер"]
    Main --> Repo["InMemoryGradebookRepository"]
    Main --> CSV["CsvResultExporter"]
    UI --> App["EvaluationFacade\nApplication / Facade"]
    Repo -. implements .-> RP["IGradebookRepository\nпорт хранения"]
    CSV -. implements .-> EP["IResultExporter\nпорт экспорта"]
    App --> RP
    App --> EP
    App --> Results["ResultService\nDomain Service"]
    App --> Book["Gradebook\nкорень агрегата"]
    RP --> Book
    Results --> Book
    Results --> Policy["IResultPolicy\nStrategy"]
    Zero["MissingAsZero"] -. implements .-> Policy
    Strict["RequireComplete"] -. implements .-> Policy
    Book --> Factory["EvaluationFactory\nсоздание проверенной оценки"]
    Book --> Model["Student / Criterion / Evaluation\nStudentId / CriterionId"]
    Factory --> Model
```

## Слои и файлы

- Domain: `hw2/include/domain/`, `hw2/src/domain/`; проверка данных, aggregate, Factory и Strategy. Зависит только от стандартной библиотеки C++.
- Application: `hw2/include/application/`, `hw2/src/application/`; сценарии Facade и порты хранения/экспорта.
- Adapters: `hw2/include/adapters/`, `hw2/src/adapters/`; память, CSV и консоль.
- Composition root: `hw2/main.cpp`, `hw2/include/Di_container.h`; единственное место с Boost.DI.

CSV-строки - внешний формат данных. В домене нет файловых путей, потоков, CSV и DI.
Repository возвращает снимок агрегата, Facade изменяет его и сохраняет после успешного выполнения сценария.
Экспорт сначала рассчитывает все строки; ошибка строгой стратегии не вызывает экспортёр.
Каждый makeInjector создаёт новые зависимости на shared_ptr, внутри контейнера используются одни экземпляры.
Это сохраняет независимость ведомостей и время жизни зависимостей после возврата и перемещения контейнера.

## Сценарий выставления оценки

```mermaid
sequenceDiagram
    participant UI as ConsoleApp
    participant App as EvaluationFacade
    participant Repo as IGradebookRepository
    participant Book as Gradebook
    participant Factory as EvaluationFactory
    UI->>App: evaluate(studentId, criterionId, score)
    App->>Repo: load()
    Repo-->>App: снимок Gradebook
    App->>Book: evaluate(...)
    Book->>Factory: create(gradebook, ids, score)
    alt неизвестный студент/критерий или недопустимый балл
        Factory-->>App: invalid_argument
        App-->>UI: ошибка; save не вызван
    else допустимая оценка
        Factory-->>Book: Evaluation
        Book->>Book: добавить или заменить оценку
        App->>Repo: save(gradebook)
        App-->>UI: успешно
    end
```

## Расчёт итога

Итог по шкале 0..10 равен `10 * sum(weight * score / maxScore) / sum(weight)`.
В знаменателе весь рубрикатор, сумма весов не обязана равняться 1.
`zero` даёт нулевой вклад за пропуск. `strict` отказывается считать при любом пропуске.
Итог не кэшируется: исправление или отмена оценки видны при следующем запросе.
Веса масштабируются относительно максимального, score делится на maxScore до взвешивания.
Суммы накапливаются в long double.
