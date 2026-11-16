#pragma once

#include <istream>
#include <memory>
#include <ostream>

#include <boost/di.hpp>

#include "adapters/Console_app.h"
#include "adapters/Csv_result_exporter.h"
#include "adapters/In_memory_repository.h"
#include "application/Evaluation_facade.h"
#include "domain/Result_service.h"

inline auto makeInjector(std::istream &in, std::ostream &out) {
    namespace di = boost::di;
    auto repository = std::make_shared<InMemoryGradebookRepository>();
    auto exporter = std::make_shared<CsvResultExporter>();
    auto results = std::make_shared<ResultService>();
    auto facade = std::make_shared<EvaluationFacade>(*repository, *results, *exporter);
    return di::make_injector(
            di::bind<IGradebookRepository>().to(repository), di::bind<IResultExporter>().to(exporter),
            di::bind<ResultService>().to(results), di::bind<EvaluationFacade>().to(facade),
            di::bind<std::istream>().to(in), di::bind<std::ostream>().to(out));
}
