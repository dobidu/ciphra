#pragma once

#include "EditorCIPHRA.h"

// Editor E6 do CIPHRA-Q (Q.dc.html, 600 × 360): cabeçalho, QUEDA e ROLO; sem TINTA, GOLPE nem medidores
// (ADR-027). Plano 05-06.
namespace ciphra::plugin::ui
{

class EditorQ final : public EditorBase
{
public:
    EditorQ(juce::AudioProcessor& p, FonteEditor& f);
    void resized() override;
};

} // namespace ciphra::plugin::ui
