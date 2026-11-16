#pragma once

#include "application/Ports.h"

class InMemoryGradebookRepository final : public IGradebookRepository {
public:
    Gradebook load() const override;
    void save(const Gradebook &gradebook) override;

private:
    Gradebook gradebook_;
};
