// SPDX-FileCopyrightText: 2026 chengzhi23 <thanhtranngoc2211@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "pages.h"

#include "base/file.h"
#include "base/i18n.h"
#include "ui/cell_layout.h"
#include "ui/color_provider.h"
#include "ui/check_box.h"
#include "ui/image.h"
#include "ui/painter.h"
#include "ui/scroll_view.h"
#include "ui/theme.h"

#include <algorithm>
#include <filesystem>

using namespace cutefish::ui;
using cutefish::i18n::format;
using cutefish::i18n::tr;
namespace fs = std::filesystem;

static constexpr double kRowHeight = 56;
static constexpr double kAppsWidth = 560;
static constexpr double kRowGap = 14;
static constexpr double kAppIconSize = 36;
static constexpr double kSizeWidth = 64;
static constexpr double kStatusGap = 10;
// More scroll, so the list stays clear of the buttons; half a row shows there
// is more.
static constexpr double kAppRowsShown = 5.5;
// The mark on the icon of a program that runs in a terminal.
static constexpr double kBadgeWidth = 18;
static constexpr double kBadgeHeight = 13;
static constexpr double kBadgeRadius = 4;

std::string appName(std::string_view id)
{
    if (id == "claude-desktop")
        return "Claude Desktop";
    if (id == "claude-code")
        return "Claude Code";
    if (id == "chatgpt")
        return "ChatGPT";
    if (id == "codex")
        return "Codex";
    if (id == "opencode-desktop")
        return "OpenCode Desktop";
    if (id == "opencode")
        return "OpenCode";
    return "ONLYOFFICE Desktop Editors";
}

static std::string appDetail(std::string_view id)
{
    if (id == "claude-desktop")
        return tr("Chat with Claude and code with it in a window.");
    if (id == "claude-code")
        return tr("Coding agent for the terminal. Quick Search finds its chats.");
    if (id == "chatgpt")
        return tr("Chat with ChatGPT and code with Codex in a window.");
    if (id == "codex")
        return tr("OpenAI's coding agent. Quick Search finds its chats.");
    if (id == "opencode-desktop")
        return tr("Code with the open-source agent in a window.");
    if (id == "opencode")
        return tr("Open-source coding agent. Quick Search finds its chats.");
    return tr("Edit Word, Excel and PowerPoint files for office work.");
}

bool networkIsUp()
{
    std::error_code error;
    for (const fs::directory_entry& entry : fs::directory_iterator("/sys/class/net", error)) {
        if (entry.path().filename() == "lo")
            continue;
        if (cutefish::base::file::read((entry.path() / "operstate").string()).value_or("").starts_with("up"))
            return true;
    }
    return false;
}

// An app's icon, with a mark when it is a program for the terminal.
class AppsPage::AppIcon : public View
{
public:
    AppIcon(const std::string& file, bool terminal)
        : m_image(Image::fromFile(dataPath("apps/" + file)))
        , m_terminal(terminal)
    {
        m_prompt = addLabel(this, ">_", 9, 700);
        m_prompt->setColor(Color::rgb(0xFFFFFF));
        m_prompt->setTextAlignment(Label::TextAlignment::Center);
        m_prompt->setVisible(terminal);
    }

protected:
    void layout() override
    {
        const double height = m_prompt->sizeHint().height;
        const RectF badge = badgeRect();
        m_prompt->setGeometry({badge.x, badge.y + rounding::centeredStart(badge.height, height), badge.width, height});
    }

    void paint(Painter& painter) override
    {
        painter.drawImage(m_image, localRect());
        if (!m_terminal)
            return;
        const RectF badge = badgeRect();
        painter.fillRoundedRect(badge, kBadgeRadius, Color::rgb(0x2A2A2F));
        painter.strokeRoundedRect(badge, kBadgeRadius, Color::rgb(0xFFFFFF), painter.borderWidth(1));
    }

private:
    RectF badgeRect() const
    {
        const RectF bounds = localRect();
        return {bounds.width - kBadgeWidth, bounds.height - kBadgeHeight, kBadgeWidth, kBadgeHeight};
    }

    Image m_image;
    Label* m_prompt;
    bool m_terminal;
};

// One app of the card: a box to tick, its icon, its name over what it is for,
// and how much it downloads.
class AppsPage::Row : public View
{
public:
    Row(const installer::App& app, Card* card)
        : m_app(app)
        , m_card(card)
    {
        m_check = addChild<CheckBox>();
        m_icon = addChild<AppIcon>(std::string(app.icon), app.terminal);
        m_title = addLabel(this, appName(app.id), 14, 500);
        m_title->setElide(Label::Elide::Right);
        m_detail = addLabel(this, appDetail(app.id), 12);
        m_detail->setElide(Label::Elide::Right);
        m_size = addLabel(this, formatSize(app.downloadSize), 12);
        m_size->setTextAlignment(Label::TextAlignment::Right);
        m_check->onToggled = [this](bool) {
            if (onToggled)
                onToggled();
        };
    }

    const installer::App& app() const { return m_app; }
    bool isChecked() const { return m_check->isChecked(); }
    void setChecked(bool checked) { m_check->setChecked(checked); }
    void setSeparatorVisible(bool visible)
    {
        m_separator = visible;
        requestPaint();
    }

    bool acceptsPointer() const override { return isEnabled(); }

    std::function<void()> onToggled;

protected:
    void layout() override
    {
        const Theme& theme = Theme::current();
        const RectF bounds = localRect();
        const SizeF check = m_check->sizeHint();
        m_check->setGeometry({kCardPadding, rounding::centeredStart(bounds.height, check.height), check.width,
                              check.height});
        const double iconLeft = kCardPadding + check.width + kRowGap;
        m_icon->setGeometry({iconLeft, rounding::centeredStart(bounds.height, kAppIconSize), kAppIconSize,
                             kAppIconSize});
        m_size->setColor(theme.disabledText);
        const double sizeHeight = m_size->sizeHint().height;
        m_size->setGeometry({bounds.width - kCardPadding - kSizeWidth, rounding::centeredStart(bounds.height, sizeHeight),
                             kSizeWidth, sizeHeight});

        const double left = iconLeft + kAppIconSize + kRowGap;
        const double width = std::max(0.0, bounds.width - kCardPadding - kSizeWidth - kRowGap - left);
        const double titleHeight = m_title->sizeHint().height;
        const double detailHeight = m_detail->sizeHint().height;
        const double top = rounding::centeredStart(bounds.height, titleHeight + 2 + detailHeight);
        m_title->setGeometry({left, top, width, titleHeight});
        m_detail->setColor(theme.disabledText);
        m_detail->setGeometry({left, top + titleHeight + 2, width, detailHeight});
    }

    void paint(Painter& painter) override
    {
        const Theme& theme = Theme::current();
        const RectF bounds = localRect();
        if (m_pressed && isEnabled()) {
            painter.save();
            const PointF origin = mapToWindow({0, 0});
            const PointF card = m_card->mapToWindow({0, 0});
            painter.clipRoundedRect({card.x - origin.x, card.y - origin.y, m_card->geometry().width,
                                     m_card->geometry().height},
                                    kCardRadius, themeCorners());
            painter.fillRect(bounds, theme.text.withAlpha(theme.darkMode ? 0.05 : 0.15));
            painter.restore();
            return;
        }
        if (m_separator)
            painter.drawHorizontalLine(kCardPadding, bounds.height - 1 / painter.scale(), bounds.width - 2 * kCardPadding,
                                       color(ColorId::Separator));
    }

    void enabledChanged() override
    {
        setOpacity(isEnabled() ? 1 : 0.5);
        m_check->setEnabled(isEnabled());
    }

    void pointerPress(const PointerEvent&) override
    {
        m_pressed = true;
        requestPaint();
    }

    void pointerRelease(const PointerEvent& event) override
    {
        m_pressed = false;
        requestPaint();
        if (!localRect().contains(event.position))
            return;
        m_check->setChecked(!m_check->isChecked());
        if (onToggled)
            onToggled();
    }

private:
    const installer::App& m_app;
    Card* m_card;
    CheckBox* m_check;
    AppIcon* m_icon;
    Label* m_title;
    Label* m_detail;
    Label* m_size;
    bool m_separator = true;
    bool m_pressed = false;
};

// The rows, one under the other, in the card's scroll view.
class AppsPage::RowColumn : public View
{
public:
    double heightForWidth(double) const override { return double(children().size()) * kRowHeight; }

protected:
    void layout() override
    {
        const double width = localRect().width;
        for (size_t i = 0; i < children().size(); ++i)
            children()[i]->setGeometry({0, double(i) * kRowHeight, width, kRowHeight});
    }
};

AppsPage::AppsPage()
{
    setThemeIcon("system-software-install");
    setTitle(tr("Choose Your Apps"));
    setSubtitle(tr("Optional. They download from the internet while Rasbora installs."));

    m_card = content()->addChild<Card>();
    m_card->setClipsChildren(true);
    m_card->setChildClipRadius(kCardRadius);
    m_scroll = m_card->addChild<ScrollView>();
    m_scroll->setCornerRadius(kCardRadius);
    m_scroll->setScrollDirections(false, true);
    RowColumn* column = m_scroll->setContent<RowColumn>();
    for (const installer::App& app : installer::apps()) {
        Row* row = column->addChild<Row>(app, m_card);
        row->onToggled = [this, row] {
            keepNeeds(*row);
            update();
        };
        m_rows.push_back(row);
    }
    m_rows.back()->setSeparatorVisible(false);
    m_status = addLabel(content(), {}, 12);
    m_status->setTextAlignment(Label::TextAlignment::Center);
    update();
}

std::vector<std::string> AppsPage::selectedApps() const
{
    std::vector<std::string> ids;
    for (const Row* row : m_rows) {
        if (row->isChecked())
            ids.emplace_back(row->app().id);
    }
    return ids;
}

void AppsPage::setSelected(const std::string& id, bool selected)
{
    for (Row* row : m_rows) {
        if (row->app().id == id && row->isEnabled()) {
            row->setChecked(selected);
            keepNeeds(*row);
        }
    }
    update();
}

void AppsPage::keepNeeds(const Row& changed)
{
    for (Row* row : m_rows) {
        const std::string_view needs = row->app().needs;
        if (needs.empty())
            continue;
        Row* needed = nullptr;
        for (Row* other : m_rows) {
            if (other->app().id == needs)
                needed = other;
        }
        if (!needed)
            continue;
        if (&changed == row && row->isChecked())
            needed->setChecked(true);
        else if (&changed == needed && !needed->isChecked())
            row->setChecked(false);
    }
}

void AppsPage::setOnline(bool online)
{
    m_online = online;
    for (Row* row : m_rows) {
        row->setEnabled(online);
        if (!online)
            row->setChecked(false);
    }
    update();
}

void AppsPage::takeStateFrom(const AppsPage& other)
{
    for (size_t i = 0; i < m_rows.size(); ++i)
        m_rows[i]->setChecked(other.m_rows[i]->isChecked());
    setOnline(other.m_online);
}

void AppsPage::update()
{
    uint64_t download = 0;
    for (const Row* row : m_rows) {
        if (row->isChecked())
            download += row->app().downloadSize;
    }
    if (!m_online)
        m_status->setText(tr("There is no network connection. Connect to a network to choose apps."));
    else if (download == 0)
        m_status->setText(tr("Nothing selected: nothing to download."));
    else
        m_status->setText(format(tr("The apps selected download about {size}."), {{"size", formatSize(download)}}));
    requestLayout();
}

double AppsPage::contentWidth() const
{
    return kAppsWidth;
}

double AppsPage::contentHeight() const
{
    return cardHeight() + kStatusGap + m_status->sizeHint().height;
}

double AppsPage::cardHeight() const
{
    return std::min(double(m_rows.size()), kAppRowsShown) * kRowHeight;
}

void AppsPage::layoutContent()
{
    const RectF bounds = content()->localRect();
    m_card->setGeometry({0, 0, bounds.width, cardHeight()});
    m_scroll->setGeometry(m_card->localRect());
    m_status->setColor(m_online ? Theme::current().text : Theme::current().disabledText);
    m_status->setGeometry({0, cardHeight() + kStatusGap, bounds.width, m_status->sizeHint().height});
}
