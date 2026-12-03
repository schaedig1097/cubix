/********************************************************************************
 *   Marker of an expected peak of the analysis suite on a 1D spectrum         *
 *                                                                              *
 *   This software is governed by the CeCILL-B license under French law.       *
 ********************************************************************************/

#include "CXSuiteMarker.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "Buttons.h"
#include "TH1.h"
#include "TLatex.h"
#include "TList.h"
#include "TVirtualPad.h"

#include "CXSuiteManager.h"

CXSuiteMarker::CXSuiteMarker(CXSuiteManager *manager, Int_t kind, Int_t target_id, const char *peak_type, Double_t energy,
                             const char *label, const char *info)
    : TArrow(energy, 0., energy, 1., 0.008, "<|"), fManager(manager), fKind(kind), fTargetId(target_id), fPeakType(peak_type),
      fEnergy(energy), fLabel(label), fInfo(info)
{
    SetAngle(40);
    SetLineWidth(1);
    SetBit(kCanDelete);
}

namespace
{
    //! first 1D histogram drawn in the pad
    TH1 *PadHistogram(TVirtualPad *pad)
    {
        if (pad == nullptr) return nullptr;
        TIter next(pad->GetListOfPrimitives());
        while (TObject *o = next())
            if (o->InheritsFrom(TH1::Class()) && ((TH1 *)o)->GetDimension() == 1 && strcmp(o->GetName(), "hframe") != 0)
                return (TH1 *)o;
        return nullptr;
    }
} // namespace

void CXSuiteMarker::Paint(Option_t *option)
{
    if (gPad == nullptr || gPad->GetLogx()) return;
    if (fEnergy < gPad->GetUxmin() || fEnergy > gPad->GetUxmax()) return;

    // place the arrow just above the data around the peak, in the current y range (zoom, log scale)
    const bool logy   = gPad->GetLogy();
    const double ymin = gPad->GetUymin(), ymax = gPad->GetUymax(); // log10 values for a log scale
    const double span = ymax - ymin;
    double local      = logy ? std::pow(10., ymin) : ymin;
    if (TH1 *h = PadHistogram(gPad))
    {
        int b1 = h->FindFixBin(fEnergy - 3.), b2 = h->FindFixBin(fEnergy + 3.);
        for (int b = b1; b <= b2; b++)
            if (b >= 1 && b <= h->GetNbinsX()) local = std::max(local, h->GetBinContent(b));
    }
    double yl = logy ? (local > 0. ? std::log10(local) : ymin) : local;
    double y1 = yl + 0.02 * span;
    double y2 = y1 + 0.10 * span;
    if (y2 > ymax - 0.12 * span)
    {
        y2 = ymax - 0.12 * span;
        y1 = std::min(y1, y2 - 0.05 * span);
    }

    fX1 = fX2 = fEnergy;
    fY1 = logy ? std::pow(10., y1) : y1;
    fY2 = logy ? std::pow(10., y2) : y2;
    TArrow::Paint(option);

    if (!fLabel.IsNull())
    {
        TLatex text;
        text.SetTextAngle(90);
        text.SetTextAlign(12);
        text.SetTextFont(42);
        text.SetTextColor(GetLineColor());
        text.PaintLatex(gPad->XtoPad(fEnergy), y2 + 0.01 * span, 90, 0.025, fLabel.Data());
    }
}

Int_t CXSuiteMarker::DistancetoPrimitive(Int_t px, Int_t py)
{
    if (gPad == nullptr || fEnergy < gPad->GetUxmin() || fEnergy > gPad->GetUxmax()) return 9999;
    return TArrow::DistancetoPrimitive(px, py);
}

void CXSuiteMarker::ExecuteEvent(Int_t event, Int_t, Int_t)
{
    // no move or resize: a click fits the peak
    if (event == kMouseMotion && gPad) gPad->SetCursor(kHand);
    if (event == kButton1Up && fManager) fManager->MarkerClicked(this, gPad);
}

char *CXSuiteMarker::GetObjectInfo(Int_t, Int_t) const
{
    return const_cast<char *>(fInfo.Data());
}
