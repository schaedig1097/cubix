/********************************************************************************
 *   Dialog to save the peaks of a fit in an analysis suite: run, detectors     *
 *   and, for each peak, the transition it belongs to.                          *
 *                                                                              *
 *   This software is governed by the CeCILL-B license under French law.       *
 ********************************************************************************/

#ifndef CXSuiteSaveDialog_H
#define CXSuiteSaveDialog_H

#include "TGFrame.h"

#include <string>
#include <utility>
#include <vector>

class TGComboBox;
class TGCheckButton;
class TGTextEntry;

class CXSuiteSaveDialog : public TGTransientFrame
{
  public:
    static constexpr int kNewRun           = -1;
    static constexpr int kSkipPeak         = -3;
    static constexpr int kUnassigned       = -2;
    static constexpr int kNewTransition    = -1;
    static constexpr int kNewKnownLine     = -4;
    //! Known lines are encoded as choices <= kLineBase
    static constexpr int kLineBase         = -1000;
    static int LineChoice(int line_id) { return kLineBase - line_id; }
    static bool IsLineChoice(int choice) { return choice <= kLineBase; }
    static int LineFromChoice(int choice) { return kLineBase - choice; }

    using Options = std::vector<std::pair<int, std::string>>; ///< (id, label)

    struct PeakRow
    {
        std::string label;
        Options options;   ///< transitions (ids >= 0) and known lines (LineChoice); unassigned and the "new" entries are added by the dialog
        int preselect = kUnassigned;
        int type_preselect = 0; ///< index in CXAnalysisSuite::PeakTypes()
    };

    struct Result
    {
        bool accepted = false;
        int run       = kNewRun;
        std::string detectors;
        std::vector<int> transitions; ///< per peak: transition id, LineChoice(line id), kUnassigned, kNewTransition, kNewKnownLine or kSkipPeak
        std::vector<int> types;       ///< per peak: index in CXAnalysisSuite::PeakTypes()
    };

  private:
    enum EButtons
    {
        kOK = 1,
        kCancel
    };

    Result *fResult = nullptr;
    TGComboBox *fRunCombo       = nullptr;
    std::vector<int> fRunIds;
    TGTextEntry *fDetectorEntry = nullptr;
    std::vector<TGCheckButton *> fSaveButtons;
    std::vector<TGComboBox *> fTransitionCombos;
    std::vector<TGComboBox *> fTypeCombos;

  public:
    CXSuiteSaveDialog(const TGWindow *main, const std::string &header, const Options &runs, int run_selected,
                      const std::string &detectors, const std::vector<PeakRow> &rows, Result *result);
    ~CXSuiteSaveDialog() override;

    void HandleButtons(Int_t id = -1);

    ClassDefOverride(CXSuiteSaveDialog, 0);
};

#endif
