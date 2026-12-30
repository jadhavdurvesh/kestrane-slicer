#pragma once

namespace Kestrane::Theme
{
inline constexpr auto stylesheet = R"(
    QWidget {
        background: #17191D;
        color: #E9EAED;
        font-family: "Segoe UI";
        font-size: 10pt;
    }
    QMainWindow { background: #17191D; }
    QFrame#Sidebar {
        background: #1D2025;
        border-right: 1px solid #2B2F36;
    }
    QFrame#Inspector {
        background: #1D2025;
        border-left: 1px solid #2B2F36;
    }
    QFrame#Viewport {
        background: #111317;
        border: 1px solid #292D34;
        border-radius: 12px;
    }
    QLabel#Brand {
        font-size: 17pt;
        font-weight: 650;
        letter-spacing: 1px;
    }
    QLabel#Muted { color: #9298A3; }
    QLabel#SectionTitle {
        color: #F2F3F5;
        font-size: 11pt;
        font-weight: 600;
    }
    QPushButton {
        background: #292E36;
        border: 1px solid #383E48;
        border-radius: 7px;
        padding: 8px 12px;
    }
    QPushButton:hover { background: #343B45; }
    QPushButton:pressed { background: #242930; }
    QPushButton#Primary {
        background: #E7E9ED;
        color: #17191D;
        border: none;
        font-weight: 600;
    }
    QPushButton#Primary:hover { background: #FFFFFF; }
    QLineEdit, QComboBox, QSpinBox {
        background: #15171B;
        border: 1px solid #353A43;
        border-radius: 6px;
        padding: 7px;
        selection-background-color: #59677B;
    }
)";
}
}
