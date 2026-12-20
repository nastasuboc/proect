import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Warships 1.0
import QtQuick.Studio.DesignEffects
import QtMultimedia

Rectangle {
    id: startMenu
    anchors.fill: parent
    color: "#f0f4f8"

    SoundEffect{
        id: clickSound
        source: "sounds/click.wav"
        volume: 1.0
    }

    AudioOutput{
        id: seaAOutput
        volume: 1.0
    }

    MediaPlayer{
        id: seaPlayer
        source: "sounds/sea.mp3"
        audioOutput: seaAOutput
        loops: MediaPlayer.Infinite
    }

    AudioOutput{
        id: musicAOutput
        volume: 0.5
    }

    MediaPlayer{
        id: musicPlayer
        source: "sounds/MenuMusic.mp3"
        audioOutput: musicAOutput
        loops: MediaPlayer.Infinite
    }

    Component.onCompleted: {
        seaPlayer.play()
        musicPlayer.play()
    }

    readonly property real refWidth: 1920
    readonly property real refHeight: 1080
    readonly property real ratio: Math.min(1.0, Math.min(width / refWidth, height / refHeight))

    GridLayout {
        id: grid
        z: 2
        columns: startMenu.width < 980 ? 1 : 2
        anchors.centerIn: parent
        columnSpacing: 5 * startMenu.ratio
        rowSpacing: 4 * startMenu.ratio

        Repeater {
            model: [
                "Одиночная игра",
                "Сетевая игра",
                "Выйти"
            ]

            Button {
                id: menuButton
                text: modelData
                font.letterSpacing: 0.3
                font.styleName: "Bold"
                font.weight: Font.ExtraBold
                palette.buttonText: "#C1C9CC"
                font.family: "Verdana"
                font.pointSize: menuButton.height * 0.17
                font.bold: true
                Layout.preferredWidth: Math.max(400, 420 * startMenu.ratio)
                Layout.preferredHeight: Math.max(110, 110 * startMenu.ratio)
                Layout.columnSpan: index === 2 && startMenu.width >= 980 ? 2 : 1
                Layout.alignment: Qt.AlignHCenter
                leftPadding: menuButton.pressed ? 8 : 2
                topPadding: menuButton.pressed ? 8 : 2

                background: Image {
                    source: menuButton.pressed? "images/ButtonBG_pressed.png" :
                            menuButton.hovered? "images/ButtonBG_hover.png" :
                                                "images/ButtonBG_not_pressed.png"
                    fillMode: Image.Stretch
                }

                TextMetrics {
                    id: textMetrics
                    text: modelData
                    font: menuButton.font
                }


                onClicked: {
                    seaPlayer.stop()
                    musicPlayer.stop()
                    clickSound.play()
                    seaPlayer.stop()

                    switch (index) {
                        case 0:
                            console.log("<Главное меню> Выбрана одиночная игра")
                            gameController.start_PvAI()
                            stackView.push("PlacementScreen.qml")
                            break

                        case 1:
                            console.log("<Главное меню> Выбрана сетевая игра")
                            gameController.start_Local()
                            root.networkPopup.open()
                            break

                        case 2:
                            console.log("<Главное меню> Выход из игры")
                            Qt.quit()
                            break
                    }
                }
            }
        }
    }

    Video{
        id: menuBG
        anchors.fill: parent
        source: "images/MenuAnimated.mp4"
        playbackRate: 1
        fillMode: VideoOutput.PreserveAspectCrop
        loops: MediaPlayer.Infinite

        Image {
            anchors.fill: parent
            source: "images/MainMenu.png"
            fillMode: Image.PreserveAspectCrop
            visible: menuBG.playbackState !== MediaPlayer.PlayingState
        }

        Component.onCompleted: play()
    }

    Text {
        id: copyright_text
        text: qsTr("Субоч Анастасия и Кудлач Алина")

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20

        color: "#C1C9CC"
        font.pixelSize: startMenu.ratio * 24
        font.styleName: "Bold"
        font.family: "Verdana"
        font.bold: true

        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

        z: 100
    }
}
