#pragma once
#include "Tree.h"

#include <QBrush>
#include <QColor>
#include <QEasingCurve>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsView>
#include <QHash>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QResizeEvent>
#include <QString>
#include <QVariantAnimation>
#include <QVector>
#include <algorithm>
#include <functional>
#include <sstream>
#include <utility>

// Draws your SplayTree<int> in a QGraphicsScene and animates every splay step.
// Idea: the in-order position of a node never changes during rotations (only its depth does),
// so each step is just "move every circle to its new spot" while the edges follow.
class TreeView : public QGraphicsView {
public:
    explicit TreeView(QWidget* parent = nullptr)
        : QGraphicsView(parent), scene_(new QGraphicsScene(this)), anim_(new QVariantAnimation(this)) {
        setScene(scene_);
        setRenderHint(QPainter::Antialiasing);
        setAlignment(Qt::AlignHCenter | Qt::AlignTop);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setBackgroundBrush(QColor("#fafafa"));
        setFrameShape(QFrame::NoFrame);

        anim_->setStartValue(0.0);
        anim_->setEndValue(1.0);
        anim_->setEasingCurve(QEasingCurve::InOutCubic);
        QObject::connect(anim_, &QVariantAnimation::valueChanged, this,
                         [this](const QVariant& v) { tick(v.toReal()); });
        QObject::connect(anim_, &QVariantAnimation::finished, this, [this] {
            current_ = target_;
            startNext();
        });
    }

    // ---- API used by the window (each one calls a function of your tree) ---------------------
    void insertKey(int key) { runOp([&] { tree_.insert(key); }); }
    void eraseKey(int key) { runOp([&] { tree_.remove(key); }); }
    bool findKey(int key) {
        bool found = false;
        runOp([&] { found = tree_.search(key); });
        return found;
    }

    void clearTree() {
        snapToEnd();
        tree_.clear();
        applyInstant(makeFrame(nullptr, "Tree cleared", -1));
        if (onNote_) onNote_("Tree cleared");
    }

    // The keys in sorted order, produced by your tree's own inorder() function.
    QString inorderText() const {
        std::ostringstream out;
        tree_.inorder(out);
        return QString::fromStdString(out.str()).trimmed();
    }

    void setStepDuration(int ms) { stepMs_ = ms; }
    void setNoteCallback(std::function<void(const QString&)> cb) { onNote_ = std::move(cb); }

protected:
    void resizeEvent(QResizeEvent* e) override {
        QGraphicsView::resizeEvent(e);
        refit();
    }

private:
    using Tree = SplayTree<int>;
    using Node = Tree::SplayNode;

    static constexpr double kR = 22.0;      // node radius
    static constexpr double kXGap = 52.0;   // horizontal distance between neighbours (in-order)
    static constexpr double kYGap = 72.0;   // vertical distance between levels
    static constexpr double kPad = 30.0;

    struct Frame {
        QString note;
        int focus = -1;
        int root = -1;
        QHash<int, QPointF> pos;
        QVector<std::pair<int, int>> edges;
    };
    struct EdgeItem {
        int a, b;
        QGraphicsLineItem* line;
    };

    QGraphicsScene* scene_;
    QVariantAnimation* anim_;
    Tree tree_;
    QHash<int, QGraphicsEllipseItem*> nodes_;
    QVector<EdgeItem> edges_;
    QVector<Frame> frames_;
    int idx_ = 0;
    Frame current_, target_;
    QHash<int, QPointF> from_;
    QRectF fitRect_;
    int stepMs_ = 500;
    std::function<void(const QString&)> onNote_;

    // ---- recording an operation -------------------------------------------------------------
    // Your tree runs the whole operation at once. Each time it calls the step hook we take a
    // snapshot of the tree; the snapshots are then played back one by one as the animation.
    template <class F>
    void runOp(F op) {
        snapToEnd();  // finish any running animation instantly
        frames_.clear();
        idx_ = 0;
        tree_.setStepHook([this](const std::string& msg, const int* focus) {
            frames_.append(makeFrame(tree_.root(), QString::fromStdString(msg), focus ? *focus : -1));
        });
        op();
        tree_.setStepHook(nullptr);
        startNext();
    }

    Frame makeFrame(const Node* root, const QString& note, int focus) const {
        Frame f;
        f.note = note;
        f.focus = focus;
        f.root = root ? root->data : -1;
        int counter = 0;
        std::function<void(const Node*, int)> walk = [&](const Node* n, int depth) {
            if (!n) return;
            walk(n->left, depth + 1);
            f.pos.insert(n->data, QPointF(counter++ * kXGap, depth * kYGap));
            walk(n->right, depth + 1);
            if (n->left) f.edges.append({n->data, n->left->data});
            if (n->right) f.edges.append({n->data, n->right->data});
        };
        walk(root, 0);
        return f;
    }

    // ---- playing frames ---------------------------------------------------------------------
    void startNext() {
        if (idx_ >= frames_.size()) return;
        prepare(frames_[idx_++]);
        if (onNote_) onNote_(target_.note);
        anim_->setDuration(std::max(stepMs_, 1));
        anim_->start();
    }

    void snapToEnd() {
        if (anim_->state() == QAbstractAnimation::Running) anim_->stop();
        if (!frames_.isEmpty()) applyInstant(frames_.last());
        frames_.clear();
        idx_ = 0;
    }

    void applyInstant(const Frame& f) {
        prepare(f);
        tick(1.0);
        current_ = f;
    }

    // Syncs the scene items with the next frame and remembers where each node starts from.
    void prepare(const Frame& next) {
        target_ = next;
        from_.clear();

        for (auto it = nodes_.begin(); it != nodes_.end();) {
            if (!next.pos.contains(it.key())) {
                scene_->removeItem(it.value());
                delete it.value();
                it = nodes_.erase(it);
            } else {
                ++it;
            }
        }
        for (auto it = next.pos.constBegin(); it != next.pos.constEnd(); ++it) {
            QGraphicsEllipseItem* item = nodes_.value(it.key(), nullptr);
            if (!item) {
                item = makeNode(it.key());
                item->setPos(it.value());
                nodes_.insert(it.key(), item);
            }
            from_.insert(it.key(), item->pos());
            item->setBrush(QBrush(colorFor(next, it.key())));
        }

        for (const EdgeItem& e : edges_) {
            scene_->removeItem(e.line);
            delete e.line;
        }
        edges_.clear();
        QPen pen(QColor("#6c757d"), 2);
        for (const auto& e : next.edges) {
            QGraphicsLineItem* line = scene_->addLine(QLineF(), pen);
            line->setZValue(-1);
            edges_.append(EdgeItem{e.first, e.second, line});
        }
        fitTo(next);
    }

    void tick(qreal t) {
        for (auto it = target_.pos.constBegin(); it != target_.pos.constEnd(); ++it) {
            const QPointF a = from_.value(it.key(), it.value());
            nodes_.value(it.key())->setPos(a + (it.value() - a) * t);
        }
        for (const EdgeItem& e : edges_)
            e.line->setLine(QLineF(nodes_.value(e.a)->pos(), nodes_.value(e.b)->pos()));
    }

    // ---- items and layout -------------------------------------------------------------------
    QGraphicsEllipseItem* makeNode(int key) {
        auto* item = new QGraphicsEllipseItem(-kR, -kR, 2 * kR, 2 * kR);
        item->setPen(QPen(QColor("#3b5bdb"), 2));
        item->setZValue(1);
        auto* label = new QGraphicsSimpleTextItem(QString::number(key), item);
        label->setBrush(Qt::black);
        QFont font = label->font();
        font.setBold(true);
        label->setFont(font);
        const QRectF br = label->boundingRect();
        label->setPos(-br.width() / 2, -br.height() / 2);
        scene_->addItem(item);
        return item;
    }

    static QColor colorFor(const Frame& f, int key) {
        if (key == f.focus) return QColor("#ffd166");  // node being accessed
        if (key == f.root) return QColor("#9ec5fe");   // root
        return QColor("#e9ecef");
    }

    void fitTo(const Frame& f) {
        double maxX = 0, maxY = 0;
        for (auto it = f.pos.constBegin(); it != f.pos.constEnd(); ++it) {
            maxX = std::max(maxX, it.value().x());
            maxY = std::max(maxY, it.value().y());
        }
        const double m = kR + kPad;
        fitRect_ = QRectF(-m, -m, maxX + 2 * m, maxY + 2 * m);
        refit();
    }

    // Scale down (never up) so the whole tree stays visible, top-centered.
    void refit() {
        if (fitRect_.isEmpty()) return;
        scene_->setSceneRect(fitRect_);
        double s = std::min({1.0, viewport()->width() / fitRect_.width(),
                             viewport()->height() / fitRect_.height()});
        s = std::max(s, 0.05);
        resetTransform();
        scale(s, s);
    }
};
