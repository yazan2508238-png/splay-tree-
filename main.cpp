#include "TreeView.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("Splay Tree Visualizer");
    window.resize(1000, 640);

    auto* view = new TreeView;

    auto* input = new QLineEdit;
    input->setPlaceholderText("Key (0-999)");
    input->setValidator(new QIntValidator(0, 999, input));
    input->setMaximumWidth(140);

    auto* insertBtn = new QPushButton("Insert");
    auto* deleteBtn = new QPushButton("Delete");
    auto* searchBtn = new QPushButton("Search");
    auto* randomBtn = new QPushButton("Random x5");
    auto* clearBtn = new QPushButton("Clear");

    auto* speed = new QSlider(Qt::Horizontal);
    speed->setRange(1, 10);
    speed->setValue(6);
    speed->setMaximumWidth(140);

    auto* status = new QLabel("Insert a key to begin.");
    status->setWordWrap(true);
    QFont f = status->font();
    f.setPointSize(f.pointSize() + 1);
    f.setBold(true);
    status->setFont(f);

    auto* legend = new QLabel(
        "<span style='background:#ffd166;color:black'>&nbsp;yellow&nbsp;</span> node being accessed"
        " &nbsp;&nbsp; <span style='background:#9ec5fe;color:black'>&nbsp;blue&nbsp;</span> root");

    // Shows the keys in sorted order, taken from your tree's inorder() function.
    auto* order = new QLabel("In-order: (empty)");
    order->setWordWrap(true);

    // ---- layout -----------------------------------------------------------------------------
    auto* bar = new QHBoxLayout;
    bar->addWidget(input);
    bar->addWidget(insertBtn);
    bar->addWidget(deleteBtn);
    bar->addWidget(searchBtn);
    bar->addWidget(randomBtn);
    bar->addWidget(clearBtn);
    bar->addStretch();
    bar->addWidget(new QLabel("Speed"));
    bar->addWidget(speed);

    auto* layout = new QVBoxLayout(&window);
    layout->addLayout(bar);
    layout->addWidget(status);
    layout->addWidget(legend);
    layout->addWidget(order);
    layout->addWidget(view, 1);

    // ---- behaviour --------------------------------------------------------------------------
    view->setNoteCallback([status](const QString& s) { status->setText(s); });

    auto refreshOrder = [=] {
        const QString keys = view->inorderText();
        order->setText(keys.isEmpty() ? QString("In-order: (empty)") : QString("In-order: ") + keys);
    };

    auto readKey = [=](int& key) {
        bool ok = false;
        key = input->text().toInt(&ok);
        if (!ok) status->setText("Enter a whole number between 0 and 999 first.");
        return ok;
    };
    auto doInsert = [=] {
        int k;
        if (!readKey(k)) return;
        view->insertKey(k);
        refreshOrder();
        input->clear();
        input->setFocus();
    };
    auto doDelete = [=] {
        int k;
        if (!readKey(k)) return;
        view->eraseKey(k);
        refreshOrder();
        input->clear();
        input->setFocus();
    };
    auto doSearch = [=] {
        int k;
        if (!readKey(k)) return;
        view->findKey(k);
    };

    QObject::connect(insertBtn, &QPushButton::clicked, doInsert);
    QObject::connect(deleteBtn, &QPushButton::clicked, doDelete);
    QObject::connect(searchBtn, &QPushButton::clicked, doSearch);
    QObject::connect(input, &QLineEdit::returnPressed, doInsert);
    QObject::connect(randomBtn, &QPushButton::clicked, [=] {
        for (int i = 0; i < 5; ++i) view->insertKey(QRandomGenerator::global()->bounded(0, 1000));
        refreshOrder();
    });
    QObject::connect(clearBtn, &QPushButton::clicked, [=] {
        view->clearTree();
        refreshOrder();
    });

    auto applySpeed = [=](int v) { view->setStepDuration(1100 - v * 100); };  // 1000 ms ... 100 ms
    QObject::connect(speed, &QSlider::valueChanged, applySpeed);
    applySpeed(speed->value());

    window.show();
    return app.exec();
}
