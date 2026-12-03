/********************************************************************************
 *   Dialog to save the peaks of a fit in an analysis suite                     *
 *                                                                              *
 *   This software is governed by the CeCILL-B license under French law.       *
 ********************************************************************************/

#include "CXSuiteSaveDialog.h"

#include <algorithm>

#include "TGButton.h"
#include "TGComboBox.h"
#include "TGLabel.h"
#include "TGTextEntry.h"

#include "CXAnalysisSuite.h"
#include "CXMainWindow.h"

CXSuiteSaveDialog::CXSuiteSaveDialog(const TGWindow *main, const std::string &header, const Options &runs,
                                     int run_selected, const std::string &detectors, const std::vector<PeakRow> &rows,
                                     Result *result)
    : TGTransientFrame(gClient->GetRoot(), main, 700, 300), fResult(result)
{
    SetCleanup(kDeepCleanup);
    SetWindowName("Save fit in the analysis suite");

    if (fResult)
    {
        fResult->accepted = false;
        fResult->transitions.assign(rows.size(), kSkipPeak);
        fResult->types.assign(rows.size(), 0);
    }

    auto *head = new TGLabel(this, header.c_str());
    head->SetTextJustify(kTextLeft);
    AddFrame(head, new TGLayoutHints(kLHintsTop | kLHintsLeft | kLHintsExpandX, 10, 10, 10, 5));

    // ---- run and detectors
    auto *hf = new TGHorizontalFrame(this);
    auto *l  = new TGLabel(hf, "Run:");
    l->SetTextColor(CXblue);
    hf->AddFrame(l, new TGLayoutHints(kLHintsCenterY | kLHintsLeft, 0, 5, 0, 0));
    fRunCombo = new TGComboBox(hf);
    fRunCombo->AddEntry("<new run>", 0);
    int selected = 0;
    for (size_t i = 0; i < runs.size(); i++)
    {
        fRunCombo->AddEntry(runs[i].second.c_str(), i + 1);
        fRunIds.push_back(runs[i].first);
        if (runs[i].first == run_selected) selected = i + 1;
    }
    fRunCombo->Select(selected, kFALSE);
    fRunCombo->Resize(220, 22);
    hf->AddFrame(fRunCombo, new TGLayoutHints(kLHintsCenterY | kLHintsLeft, 0, 20, 0, 0));

    l = new TGLabel(hf, "Detectors:");
    l->SetTextColor(CXblue);
    hf->AddFrame(l, new TGLayoutHints(kLHintsCenterY | kLHintsLeft, 0, 5, 0, 0));
    fDetectorEntry = new TGTextEntry(hf, detectors.c_str());
    fDetectorEntry->SetToolTipText("Detectors summed in this histogram, separated by '+' (ex: C1+C5)");
    fDetectorEntry->Resize(180, fDetectorEntry->GetDefaultHeight());
    hf->AddFrame(fDetectorEntry, new TGLayoutHints(kLHintsCenterY | kLHintsLeft, 0, 0, 0, 0));
    AddFrame(hf, new TGLayoutHints(kLHintsTop | kLHintsLeft | kLHintsExpandX, 10, 10, 5, 10));

    // ---- one row per peak
    auto *group = new TGGroupFrame(this, "Peaks (check the ones to save, and choose their type and transition or known line)",
                                   kVerticalFrame);
    group->SetTextColor(CXblue);
    for (size_t i = 0; i < rows.size(); i++)
    {
        auto *row  = new TGHorizontalFrame(group);
        auto *save = new TGCheckButton(row, rows[i].label.c_str());
        save->SetState(kButtonDown);
        row->AddFrame(save, new TGLayoutHints(kLHintsCenterY | kLHintsLeft, 0, 10, 0, 0));

        auto *combo = new TGComboBox(row);
        combo->AddEntry("unassigned", kUnassigned);
        combo->AddEntry("<new transition...>", kNewTransition);
        combo->AddEntry("<new known line...>", kNewKnownLine);
        for (auto &opt : rows[i].options) combo->AddEntry(opt.second.c_str(), opt.first);
        combo->Select(rows[i].preselect, kFALSE);
        combo->Resize(400, 22);
        row->AddFrame(combo, new TGLayoutHints(kLHintsCenterY | kLHintsRight, 0, 0, 0, 0));

        auto *type = new TGComboBox(row);
        const auto &types = CXAnalysisSuite::PeakTypes();
        for (size_t t = 0; t < types.size(); t++) type->AddEntry(types[t].c_str(), t);
        type->Select(rows[i].type_preselect, kFALSE);
        type->Resize(120, 22);
        row->AddFrame(type, new TGLayoutHints(kLHintsCenterY | kLHintsRight, 0, 5, 0, 0));

        group->AddFrame(row, new TGLayoutHints(kLHintsTop | kLHintsLeft | kLHintsExpandX, 0, 0, 4, 4));
        fSaveButtons.push_back(save);
        fTransitionCombos.push_back(combo);
        fTypeCombos.push_back(type);
    }
    AddFrame(group, new TGLayoutHints(kLHintsTop | kLHintsLeft | kLHintsExpandX, 10, 10, 0, 5));

    // ---- buttons
    auto *bf = new TGHorizontalFrame(this);
    auto *ok = new TGTextButton(bf, "Save", kOK);
    ok->Connect("Clicked()", "CXSuiteSaveDialog", this, Form("HandleButtons(=%d)", kOK));
    bf->AddFrame(ok, new TGLayoutHints(kLHintsCenterY | kLHintsExpandX, 5, 5, 0, 0));
    auto *cancel = new TGTextButton(bf, "Cancel", kCancel);
    cancel->Connect("Clicked()", "CXSuiteSaveDialog", this, Form("HandleButtons(=%d)", kCancel));
    bf->AddFrame(cancel, new TGLayoutHints(kLHintsCenterY | kLHintsExpandX, 5, 5, 0, 0));
    bf->Resize(200, ok->GetDefaultHeight());
    AddFrame(bf, new TGLayoutHints(kLHintsBottom | kLHintsCenterX, 0, 0, 10, 10));

    MapSubwindows();
    Resize(std::max<UInt_t>(GetDefaultWidth(), 800), GetDefaultHeight());
    CenterOnParent();
    MapWindow();
    gClient->WaitFor(this);
}

CXSuiteSaveDialog::~CXSuiteSaveDialog() = default; // kDeepCleanup: the frames are deleted by TGCompositeFrame

void CXSuiteSaveDialog::HandleButtons(Int_t id)
{
    if (id == kOK && fResult)
    {
        fResult->accepted = true;
        int sel           = fRunCombo->GetSelected();
        fResult->run      = (sel <= 0 || sel > (int)fRunIds.size()) ? kNewRun : fRunIds[sel - 1];
        fResult->detectors = fDetectorEntry->GetText();
        for (size_t i = 0; i < fSaveButtons.size(); i++)
        {
            fResult->transitions[i] =
                (fSaveButtons[i]->GetState() == kButtonDown) ? fTransitionCombos[i]->GetSelected() : kSkipPeak;
            fResult->types[i] = std::max(0, fTypeCombos[i]->GetSelected());
        }
    }

    if (id == kOK || id == kCancel) DeleteWindow();
}
