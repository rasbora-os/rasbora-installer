// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "pages.h"

#include "base/i18n.h"
#include "ui/cell_layout.h"
#include "ui/icon.h"
#include "ui/painter.h"
#include "ui/progress_bar.h"
#include "ui/theme.h"

#include <algorithm>

using namespace cutefish::ui;
using cutefish::i18n::format;
using cutefish::i18n::tr;

static constexpr double kProgressWidth = 320;
static constexpr double kProgressHeight = 6;
static constexpr double kProgressGap = 12;
static constexpr double kBadgeSize = 72;
static constexpr double kBadgeGlyph = 32;
// Over and under the error's text; kCardPadding beside it.
static constexpr double kErrorPadding = 16;

// A filled circle with a white glyph, for how it ended.
class Badge : public View
{
public:
    Badge(const char* glyph, Color color)
        : m_color(color)
    {
        m_glyph = addChild<Icon>(glyph, kBadgeGlyph);
        m_glyph->setColor(Color::rgb(0xFFFFFF));
    }

protected:
    void layout() override
    {
        const RectF bounds = localRect();
        m_glyph->setGeometry({rounding::centeredStart(bounds.width, kBadgeGlyph),
                              rounding::centeredStart(bounds.height, kBadgeGlyph), kBadgeGlyph, kBadgeGlyph});
    }

    void paint(Painter& painter) override
    {
        painter.fillEllipse(localRect(), m_color);
    }

private:
    Color m_color;
    Icon* m_glyph;
};

ProgressPage::ProgressPage()
    : Page(Kind::Hero)
{
    setIcon(std::make_unique<Picture>(dataPath("logo.svg")), kLogoWidth, kLogoHeight);
    setTitle(tr("Installing Rasbora"));
    m_bar = content()->addChild<ProgressBar>();
    m_stageText = addLabel(content(), {}, 13);
    m_stageText->setTextAlignment(Label::TextAlignment::Center);
    m_hint = addLabel(this, tr("Keep the computer on until the installation is complete."), 12);
    m_hint->setTextAlignment(Label::TextAlignment::Center);
    setProgress(installer::kStagePrepare, 0);
}

void ProgressPage::setProgress(const std::string& stage, double fraction)
{
    m_stage = stage;
    m_fraction = fraction;
    std::string text = tr("Preparing the disk…");
    if (stage == installer::kStageCopy)
        text = tr("Copying the system…");
    else if (stage == installer::kStageConfigure)
        text = tr("Setting up your account and settings…");
    else if (stage == installer::kStageBootloader)
        text = tr("Installing the boot loader…");
    else if (stage == installer::kStageApps)
        text = tr("Installing apps…");
    else if (stage == installer::kStageFinish)
        text = tr("Finishing…");
    m_stageText->setText(text);
    m_bar->setValue(std::clamp(fraction, 0.0, 1.0));
}

void ProgressPage::takeStateFrom(const ProgressPage& other)
{
    setProgress(other.m_stage, other.m_fraction);
}

double ProgressPage::contentHeight() const
{
    return kProgressHeight + kProgressGap + m_stageText->sizeHint().height;
}

void ProgressPage::layout()
{
    Page::layout();
    const RectF bounds = localRect();
    const double hintHeight = m_hint->sizeHint().height;
    m_hint->setColor(Theme::current().disabledText);
    m_hint->setGeometry({kWindowMargin,
                         bounds.height - kWindowMargin - kButtonHeight
                                 + rounding::centeredStart(kButtonHeight, hintHeight),
                         std::max(0.0, bounds.width - 2 * kWindowMargin), hintHeight});
}

void ProgressPage::layoutContent()
{
    const double width = content()->geometry().width;
    const double barWidth = std::min(kProgressWidth, width);
    m_bar->setGeometry({rounding::centeredStart(width, barWidth), 0, barWidth, kProgressHeight});
    m_stageText->setColor(Theme::current().disabledText);
    m_stageText->setGeometry({0, kProgressHeight + kProgressGap, width, m_stageText->sizeHint().height});
}

ResultPage::ResultPage()
    : Page(Kind::Hero)
{
    m_card = content()->addChild<Card>();
    m_error = addLabel(m_card, {}, 12);
    m_error->setWrap(true);
    m_error->setWrapAnywhere(true);
    m_error->setMaximumLineCount(8);
    m_error->setElide(Label::Elide::Right);
}

void ResultPage::setBadge(const char* glyph, Color color)
{
    setIcon(std::make_unique<Badge>(glyph, color), kBadgeSize, kBadgeSize);
}

void ResultPage::setSucceeded()
{
    setBadge("check", accent::green);
    setTitle(tr("Rasbora Is Installed"));
    setSubtitle(tr("Restart the computer and remove the installation medium to start using Rasbora."));
    m_error->setText({});
    requestLayout();
}

void ResultPage::setFailed(const std::string& error)
{
    setBadge("close", accent::red);
    setTitle(tr("The Installation Failed"));
    setSubtitle(format(tr("Rasbora could not be installed. The details are in {path}."),
                       {{"path", "/var/log/cutefish-installer.log"}}));
    m_error->setText(error);
    requestLayout();
}

double ResultPage::contentHeight() const
{
    if (m_error->text().empty())
        return 0;
    return m_error->heightForWidth(kContentWidth - 2 * kCardPadding) + 2 * kErrorPadding;
}

void ResultPage::layoutContent()
{
    const RectF bounds = content()->localRect();
    m_card->setVisible(!m_error->text().empty());
    m_card->setGeometry(bounds);
    m_error->setColor(Theme::current().disabledText);
    m_error->setGeometry(bounds.adjusted(kCardPadding, kErrorPadding, -kCardPadding, -kErrorPadding));
}
