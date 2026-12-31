#pragma once

#include "ServiceRules.hpp"

namespace Church {
struct Label {
    Byte cells[39]{};
    consteval Label(const char32_t* s) {
        unsigned n = 0;
        while (*s) cells[n++] = Font::glyph(*s++);
        cells[n] = 255;
    }
};
template<Label caption> consteval const Byte* operator""_label() { return caption.cells; }
class Service {
    // Keep only the two status rows and the lower part of the plane in RAM.
    // The surrounding scene stays intact while text and highlights change.
    static constexpr unsigned top = 11, width = MD::columns, rows = 2+MD::rows-top;
    static constexpr Byte restoreCell = 255;
    struct alignas(2) Block {
        Byte cells[4];
        unsigned bits() const { return __builtin_bit_cast(unsigned,*this); }
    };
    using Surface = Block[rows][width/4];
    Surface target_{}, shown_{};
    unsigned row_{rows}, block_{};
    Session game_;

    static constexpr unsigned row(unsigned y) {
        return y < 2 ? y : y-top+2;
    }
    void put(unsigned x, unsigned y, Byte tile) {
        target_[row(y)][x/4].cells[x%4] = tile;
    }
    void line(unsigned x, unsigned y, unsigned n) {
        for (unsigned i = 0; i < n; ++i) put(x+i,y,Font::rule);
        put(x,y,Font::corner);
        put(x+n-1,y,Font::corner);
    }
    const Byte* tr(const Byte* ru, const Byte* en) const {
        return game_.ru ? ru : en;
    }
    void text(unsigned x, unsigned y, const Byte* s, bool gold = false) {
        for (; *s != 255 && x < width; ++s)
            put(x++, y, *s + (gold ? Font::count : 0));
    }
    template<unsigned W, unsigned H>
    void copy(unsigned x, unsigned y, const Data::Copy<W,H>& block, bool gold = false) {
        for (unsigned j = 0; j < H; ++j)
            for (unsigned i = 0; i < W; ++i)
                put(x+i, y+j, block.cells[j][i] + (gold ? Font::count : 0));
    }
    void number(unsigned x, unsigned y, unsigned n) {
        do {
            put(x--, y, Font::glyph(U'0') + n % 10);
            n /= 10;
        } while (n);
    }
    void change(unsigned x, unsigned y, int n) {
        text(x,y,n < 0 ? U"-"_label : U"+"_label,true);
        number(x+3,y,n < 0 ? -n : n);
    }
    void finding(unsigned y, const Finding& item) {
        static constexpr const Byte* names[][2]{
            {U"Pilgrim's candles"_label, U"Свечи паломника"_label}, {U"Cursed candles"_label, U"Проклятые свечи"_label},
            {U"Blessed chalice"_label, U"Освящённая чаша"_label}, {U"Desecrated chalice"_label, U"Осквернённая чаша"_label},
            {U"Mark of the three candles"_label, U"Знак трёх свечей"_label}, {U"Inverted mark"_label, U"Перевёрнутый знак"_label},
            {U"Church bells"_label, U"Благовест"_label}, {U"Whispers"_label, U"Шёпот"_label}
        };
        text(3,y,names[item.kind][game_.ru],true);
        if (item.kind == 6) text(30,y,U"×1.15"_label);
        else change(31,y,item.amount());
    }
    void inspection() {
        static constexpr const Byte* places[][2]{
            {U"By the confessional"_label, U"У исповедальни"_label}, {U"On a pew"_label, U"На скамье"_label},
            {U"Behind a pillar"_label, U"За колонной"_label}, {U"On the wall"_label, U"На стене"_label}
        };
        const auto& item = game_.effects[game_.inspect-1];
        text(3,12,tr(U"Эффекты духа"_label,U"Spirit effects"_label),true);
        number(31,12,game_.inspect);
        put(32,12,Font::glyph(U'/'));
        number(34,12,game_.count);
        finding(15,item);
        if (item.site >= 0) {
            const auto kind = Data::sites[item.site].kind;
            text(3,17,places[kind][game_.ru]);
            if (game_.canClean) text(3,22,tr(U"A  Убрать"_label,U"A  Remove"_label),true);
            else text(3,22,tr(U"Подойдите ближе к находке"_label,U"Move closer to remove the trace"_label));
        } else text(3,17,tr(U"Действует на весь храм"_label,U"Affects the whole church"_label));
        text(3,19,tr(U"Осталось исповедей"_label,U"Confessions left"_label));
        number(34,19,item.visits);
    }
    void verdict() {
        const bool fake = game_.visitor == Visitor::Impostor;
        const auto message = game_.success ?
            fake ? tr(U"Самозванец изгнан."_label,U"The impostor was banished."_label) :
            demon() ? tr(U"Демон раскаялся."_label,U"The demon repented."_label) :
            tr(U"Грехи отпущены."_label,U"The sins were forgiven."_label) :
            fake ? tr(U"Демон обманул вас."_label,U"The demon deceived you."_label) :
            tr(U"Вы изгнали раскаявшегося."_label,U"You drove away a penitent."_label);
        text(3,12,tr(U"Базовый дух"_label,U"Base spirit"_label),true);
        change(31,12,game_.delta);
        text(3,14,message);
        if (game_.trace) finding(17,game_.effects[game_.trace-1]);
        if (game_.bells) text(3,19,tr(U"Благовест укрепил дух храма."_label,U"The bells lift the spirit."_label));
        else if (!game_.success) text(3,19,tr(U"У алтаря появилась тень."_label,U"A shadow appeared at the altar."_label));
        text(3,22,game_.success ? tr(U"A  Позвать следующего"_label,U"A  Next visitor"_label) :
                                     tr(U"A  Встретить тень"_label,U"A  Face the shadow"_label),true);
    }
    void conversation() {
        const auto& node = Data::story[game_.node];
        text(3,12,demon() ? tr(U"Демон"_label,U"Demon"_label) : tr(U"Прихожанин"_label,U"Parishioner"_label),true);
        copy(3,14,node.line[game_.ru]);
        for (unsigned i = 0; i < node.count; ++i) {
            const bool chosen = i == game_.focus;
            if (chosen) text(3,18+i*2,U">"_label,true);
            copy(5,18+i*2,node.options[i].text[game_.ru],chosen);
        }
    }
    void panel() {
        line(1,top,38);
        put(19,top,Font::cross);
        put(20,top,Font::cross);
        if (game_.inspect) inspection();
        else if (game_.phase == Phase::Listening) conversation();
        else if (game_.phase == Phase::Result) verdict();
        else if (game_.phase == Phase::Intrusion) {
            text(3,12,tr(U"Вторжение"_label,U"Intrusion"_label),true);
            text(3,15,tr(U"Демон пришёл вне очереди."_label,U"A demon slipped past the queue."_label));
            text(3,17,tr(U"Его шёпот ослабит дух храма."_label,U"Whispers weaken the church spirit."_label));
            text(3,22,tr(U"A  Изгнать тень"_label,U"A  Banish the shadow"_label),true);
        } else {
            text(3,12,tr(U"Исповедальня"_label,U"Confessional"_label),true);
            text(3,16,game_.phase == Phase::Arriving ? tr(U"Слышны шаги…"_label,U"Footsteps approach…"_label) :
                                                       tr(U"Молчание."_label,U"Silence."_label));
        }
    }
    void status() {
        put(1,0,Font::cross);
        text(3,0,tr(U"Служба"_label,U"Service"_label),true);
        number(15,0,game_.round);
        put(18,0,Font::corner);
        text(20,0,tr(U"Исповедь"_label,U"Confession"_label),true);
        number(34,0,game_.position);
        text(35,0,U"/"_label);
        number(38,0,Data::rules.visitors);
        text(3,1,tr(U"Дух храма"_label,U"Spirit"_label));
        number(15,1,game_.spirit);
        for (int i = 0; i < 19; ++i)
            put(20+i,1,i * 100 + 50 <= game_.spirit * 19 ? Font::full : Font::empty);

        line(1,25,38);
        if (game_.inspect) text(2,26,tr(U"B  Назад      C  Следующий эффект"_label,U"B  Back       C  Next effect"_label),true);
        else if (game_.inside) text(2,26,tr(U"A  Выбрать    B  Выйти"_label,U"A  Confirm    B  Leave"_label),true);
        else if (game_.near) text(2,26,tr(U"A  Войти в исповедальню"_label,U"A  Enter the confessional"_label),true);
        else text(2,26,tr(U"Подойдите к исповедальне у стены"_label,U"Approach the booth by the far wall"_label));
        if (game_.count) text(2,27,tr(U"C  Осмотреть"_label,U"C  Inspect"_label));
        else text(2,27,tr(U"Нет следов"_label,U"No traces"_label));
        text(28,27,tr(U"START  EN"_label,U"START  RU"_label));
    }
    void compose() {
        for (auto& line : target_) for (auto& block : line) block = {};
        status();
        if (paused()) {
            for (unsigned y = top; y < 25; ++y) {
                put(0,y,restoreCell);
                put(width-1,y,restoreCell);
            }
            panel();
        } else
            for (unsigned i = row(top); i < row(25); ++i)
                for (auto& block : target_[i]) block = {{255,255,255,255}};
        game_.dirty = false;
        row_ = block_ = 0;
    }

public:
    void start(bool pal) {
        game_.pal = pal;
        game_.arrive(false);
        Font::upload();
        for (auto& line : shown_) for (auto& block : line) block = {{255,255,255,255}};
    }
    Cue step(unsigned pressed, int x, int y) { return game_.step(pressed,x,y); }
    bool paused() const { return game_.inside || game_.inspect; }
    bool inside() const { return game_.inside; }
    Phase phase() const { return game_.phase; }
    bool apparition() const { return game_.visitor == Visitor::Apparition; }
    bool demon() const {
        return apparition() || game_.visitor == Visitor::Penitent ||
            (game_.visitor == Visitor::Impostor &&
                (phase() == Phase::Result || phase() == Phase::Departing));
    }
    unsigned framesLeft() const { return game_.timer; }
    void eachTrace(auto&& draw) const {
        for (unsigned i = 0; i < game_.count; ++i) {
            const auto& effect = game_.effects[i];
            if (effect.site >= 0) {
                auto site = Data::sites[effect.site];
                draw(site.x,site.y,effect.amount() > 0);
            }
        }
    }
    // Cap the transfer even when opening or restoring the entire dialogue.
    // A settled screen has no text work and no VDP writes.
    void draw(auto&& restore) {
        if (game_.dirty) compose();
        unsigned remaining = 90;
        // Check four adjacent cells with one aligned compare. Keep the row
        // and column separately to avoid software division per VDP write.
        for (; row_ < rows; ++row_) {
            const auto y = row_ < 2 ? row_ : row_+top-2;
            while (block_ < width/4) {
                unsigned i = block_++;
                const auto& next = target_[row_][i];
                auto& prev = shown_[row_][i];
                if (next.bits() == prev.bits()) continue;
                for (unsigned j = 0; j < 4; ++j) {
                    const Byte value = next.cells[j];
                    if (value == prev.cells[j]) continue;
                    if (value == restoreCell) restore(i*4+j,y);
                    else MD::cell(i*4+j,y,MD::Word(0xe000 | (Font::first + value)));
                    --remaining;
                }
                prev = next;
                if (remaining < 4) return;
            }
            block_ = 0;
        }
    }
};
}
