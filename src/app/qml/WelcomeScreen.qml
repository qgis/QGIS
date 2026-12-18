import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Controls.Material

import org.qgis.app

import "components"

Item {
  id: welcomeScreen

  property bool narrowLayout: height < 350 || width < 480
  property real layoutSizeFactor: width > 1200 && height > 880 ? 1.25 : 1

  property real titleFontSize: Application.font.pointSize * 1.3 * layoutSizeFactor
  property real largeFontSize: Application.font.pointSize * 1.1 * layoutSizeFactor
  property real normalFontSize: Application.font.pointSize * layoutSizeFactor
  property real smallFontSize: Application.font.pointSize * 0.95 * layoutSizeFactor
  property real tinyFontSize: Application.font.pointSize * 0.925 * layoutSizeFactor

  width: 2100
  height: 1420

  Material.accent: "#93b023"
  Material.foreground: "#ffffff"

  ColumnLayout {
    anchors.fill: parent
    anchors.margins: 20

    Rectangle {
      id: mainCard

      property bool tinyHeight: height < 175
      property bool shortHeight: height < 350

      Layout.fillWidth: true
      Layout.fillHeight: true
      radius: 10
      color: "#002033"
      clip: true

      GridLayout {
        anchors {
          top: parent.top
          left: parent.left
          right: parent.right
          bottom: footer.top
          topMargin: mainCard.shortHeight ? 16 : 20
          leftMargin: 28
          rightMargin: 28
          bottomMargin: 8
        }
        columns: welcomeScreen.narrowLayout ? 1 : 2
        columnSpacing: 20
        rowSpacing: welcomeScreen.narrowLayout ? 0 : 10

        Column {
          Layout.maximumWidth: welcomeScreen.narrowLayout ? parent.width : parent.width * 0.52
          Layout.fillWidth: true
          Layout.preferredHeight: mainCard.shortHeight ? 0 : -1
          Layout.alignment: Qt.AlignTop
          spacing: 10
          clip: true

          Image {
            source: "images/qgis.svg"
            height: welcomeScreen.narrowLayout ? 35 : 50
            width: 160
            fillMode: Image.PreserveAspectFit
            horizontalAlignment: Image.AlignLeft
            smooth: true
            mipmap: true
          }

          Text {
            width: parent.width
            text: qsTr("Spatial without Compromise")
            font.pointSize: normalFontSize
            font.bold: true
            wrapMode: Text.WordWrap

            color: "#e0e9ed"
          }
          
          Rectangle {
            width: parent.width
            height: 1
            color: "#566775"
          }
        }


        ColumnLayout {
          Layout.fillWidth: true
          Layout.fillHeight: true
          Layout.rowSpan: 2
          spacing: 8

          Item {
            Layout.fillWidth: true
            Layout.preferredHeight: tabBar.implicitHeight

            Rectangle {
              width: parent.width
              height: 1
              color: "#566775"
              anchors.bottom: parent.bottom
            }

            TabBar {
              id: tabBar
              width: parent.width
              background: Item {
                anchors.fill: parent
              }
              clip: true

              TabButton {
                text: qsTr("Recent")
                font.pointSize: largeFontSize
                font.bold: true
                visible: recentProjectsListView.count > 0
                width: recentProjectsListView.count > 0 ? implicitWidth : 0
                background: null
                focusPolicy: Qt.NoFocus
              }
              TabButton {
                text: qsTr("Templates")
                width: implicitWidth
                font.pointSize: largeFontSize
                font.bold: true
                background: null
                focusPolicy: Qt.NoFocus
              }

              onCurrentIndexChanged: focusCurrentList()

              function focusCurrentList() {
                if (currentIndex === 0) {
                  recentProjectsListView.forceActiveFocus();
                }
                else if (currentIndex === 1) {
                  templateProjectsListView.forceActiveFocus();
                }
              }
            }
          }

          Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
              id: recentProjectsListView
              anchors.fill: parent
              spacing: 8
              clip: true
              visible: tabBar.currentIndex === 0
              maximumFlickVelocity: 2000

              model: recentProjectsModel

              delegate: ProjectCard {
                width: recentProjectsListView.width - 12
                title: Title || ""
                // Add invisible spaces after slash and backslash characters to help wrapping paths
                subtitle: (ProjectNativePath || ProjectPath || "").replace(/([\\\/])/g,"$1\u200b")
                crs: Crs
                imageSource: PreviewImagePath || ""
                isEnabled: Exists
                isPinned: Pinned
                isSelected: recentProjectsListView.currentIndex === index
                radius: 6

                onClicked: (mouse) => {
                  tabBar.focusCurrentList()
                  recentProjectsListView.currentIndex = index;

                  if (mouse.button === Qt.RightButton) {
                    recentProjectsMenu.projectIndex = index;
                    recentProjectsMenu.projectPinned = Pinned;
                    recentProjectsMenu.projectExists = Exists;
                    recentProjectsMenu.projectHasNativePath = HasNativePath;

                    const point = mapToItem(recentProjectsListView, mouse.x, mouse.y);
                    recentProjectsMenu.popup(point.x, point.y);
                  }
                }

                onDoubleClicked: (mouse) => {
                  if (mouse.button === Qt.LeftButton) {
                    activate();
                  }
                }

                function activate() {
                  if (isEnabled) {
                    welcomeScreenController.openProject(ProjectPath);
                    welcomeScreenController.hideScene();
                    recentProjectsListView.currentIndex = 0;
                  }
                }
              }

              ScrollBar.vertical: CustomScrollBar {
                policy: ScrollBar.AsNeeded
              }
              
              onCountChanged: {
                if (count == 0 && tabBar.currentIndex == 0) {
                  tabBar.currentIndex = 1;
                }
              }

              Keys.onPressed: (event) => {
                if (event.key === Qt.Key_Right) {
                  tabBar.currentIndex = 1;
                  event.accepted = true;
                  return;
                }

                if (!currentItem)
                  return;

                if (event.key === Qt.Key_Enter || event.key === Qt.Key_Return) {
                  currentItem.activate();
                  event.accepted = true;
                }
              }

              Menu {
                id: recentProjectsMenu

                property int projectIndex: 0
                property bool projectPinned: false
                property bool projectExists: false
                property bool projectHasNativePath: false

                background: Rectangle {
                  implicitWidth: 200
                  implicitHeight: recentProjectsMenu.Material.menuItemHeight
                  radius: recentProjectsMenu.Material.roundedScale
                  color: recentProjectsMenu.Material.dialogColor
                  border.color: recentProjectsMenu.Material.listHighlightColor
                  border.width: 1
                }
                
                MenuItem {
                  text: qsTr("Open Project")
                  enabled: recentProjectsMenu.projectExists
                  visible: enabled
                  height: enabled ? implicitHeight : 0
                  onClicked: {
                    const delegate = recentProjectsListView.itemAtIndex( recentProjectsMenu.projectIndex );
                    if ( delegate )
                      delegate.activate();
                  }
                  background: Rectangle {
                    implicitWidth: 200
                    implicitHeight: parent.Material.menuItemHeight
                    color: parent.highlighted ? parent.Material.listHighlightColor : "transparent"
                  }
                }
                MenuItem {
                  text: recentProjectsMenu.projectPinned? qsTr("Unpin from List") : qsTr("Pin to List")
                  onClicked: {
                    if (recentProjectsMenu.projectPinned) {
                      recentProjectsModel.unpinProject(recentProjectsMenu.projectIndex);
                    } else {
                      recentProjectsModel.pinProject(recentProjectsMenu.projectIndex);
                    }
                  }
                  background: Rectangle {
                    implicitWidth: 200
                    implicitHeight: parent.Material.menuItemHeight
                    color: parent.highlighted ? parent.Material.listHighlightColor : "transparent"
                  }
                }
                MenuItem {
                  text: qsTr("Refresh")
                  enabled: !recentProjectsMenu.projectExists
                  visible: enabled
                  height: enabled ? implicitHeight : 0
                  onClicked: {
                    recentProjectsModel.recheckProject(recentProjectsMenu.projectIndex);
                  }
                  background: Rectangle {
                    implicitWidth: 200
                    implicitHeight: parent.Material.menuItemHeight
                    color: parent.highlighted ? parent.Material.listHighlightColor : "transparent"
                  }
                }
                MenuItem {
                  text: qsTr("Open Directory")
                  enabled: recentProjectsMenu.projectExists && recentProjectsMenu.projectHasNativePath
                  visible: enabled
                  height: enabled ? implicitHeight : 0
                  onClicked: {
                    recentProjectsModel.openProject(recentProjectsMenu.projectIndex);
                  }
                  background: Rectangle {
                    implicitWidth: 200
                    implicitHeight: parent.Material.menuItemHeight
                    color: parent.highlighted ? parent.Material.listHighlightColor : "transparent"
                  }
                }
                MenuItem {
                  text: qsTr("Remove from List")
                  onClicked: {
                    recentProjectsModel.removeProject(recentProjectsMenu.projectIndex);
                  }
                  background: Rectangle {
                    implicitWidth: 200
                    implicitHeight: parent.Material.menuItemHeight
                    color: parent.highlighted ? parent.Material.listHighlightColor : "transparent"
                  }
                }
                MenuSeparator {}
                MenuItem {
                  text: qsTr("Clear List…")
                  onClicked: {
                    welcomeScreenController.clearRecentProjects();
                  }
                  background: Rectangle {
                    implicitWidth: 200
                    implicitHeight: parent.Material.menuItemHeight
                    color: parent.highlighted ? parent.Material.listHighlightColor : "transparent"
                  }
                }
              }
            }

            ListView {
              id: templateProjectsListView
              anchors.fill: parent
              spacing: 8
              clip: true
              visible: tabBar.currentIndex === 1
              maximumFlickVelocity: 2000

              model: templateProjectsModel

              // Group the templates by directory: a header is shown each time the
              // section changes between two consecutive projects.
              section.property: "Section"
              section.criteria: ViewSection.FullString
              section.delegate: Item {
                id: sectionHeader
                required property string section

                width: templateProjectsListView.width - 12
                height: section === "" ? 24 : sectionTitle.implicitHeight + 20

                Text {
                  id: sectionTitle
                  visible: sectionHeader.section !== ""
                  anchors.left: parent.left
                  anchors.right: parent.right
                  anchors.top: parent.top
                  anchors.topMargin: 8
                  anchors.leftMargin: 4
                  text: sectionHeader.section
                  font.pointSize: smallFontSize
                  font.bold: true
                  color: "#ffffff"
                  elide: Text.ElideMiddle
                }

                Rectangle {
                  width: parent.width
                  height: 1
                  color: "#566775"
                  anchors.bottom: parent.bottom
                  anchors.bottomMargin: sectionHeader.section === "" ? 12 : 6
                }
              }

              delegate: ProjectCard {
                width: templateProjectsListView.width - 12
                backgroundColor: CanvasColor || "#ffffff"
                title: Title || ""
                subtitle: Crs || ""
                imageSource: {
                  switch (Type) {
                  case TemplateProjectsModel.TemplateType.Blank:
                    return "";
                  case TemplateProjectsModel.TemplateType.Basemap:
                    return "../images/basemap.jpg";
                  default:
                    return PreviewImagePath || "";
                  }
                }
                isSelected: templateProjectsListView.currentIndex === index
                radius: 6

                onClicked: (mouse) => {
                  tabBar.focusCurrentList()
                  templateProjectsListView.currentIndex = index;

                  if (mouse.button === Qt.RightButton) {
                    templateProjectsMenu.templateIndex = index;
                    templateProjectsMenu.templateDeletable = ( Type === TemplateProjectsModel.TemplateType.File && Writable );

                    const point = mapToItem(templateProjectsListView, mouse.x, mouse.y);
                    templateProjectsMenu.popup(point.x, point.y);
                  }
                }

                onDoubleClicked: (mouse) => {
                  if (mouse.button === Qt.LeftButton) {
                    activate();
                  }
                }

                function activate() {
                  switch (Type) {
                  case TemplateProjectsModel.TemplateType.Blank:
                    welcomeScreenController.createBlankProject(); //#spellok
                    welcomeScreenController.hideScene();
                    return;
                  case TemplateProjectsModel.TemplateType.Default:
                    welcomeScreenController.createDefaultProject(); //#spellok
                    welcomeScreenController.hideScene();
                    return;
                  case TemplateProjectsModel.TemplateType.Basemap:
                    welcomeScreenController.createProjectFromBasemap();
                    welcomeScreenController.hideScene();
                    return;
                  default:
                    welcomeScreenController.createProjectFromTemplate(TemplateNativePath || ""); //#spellok
                    welcomeScreenController.hideScene();
                    return;
                  }
                }
              }

              ScrollBar.vertical: CustomScrollBar {
                policy: ScrollBar.AsNeeded
              }

              Keys.onPressed: (event) => {
                if (event.key === Qt.Key_Left && recentProjectsListView.count > 0) {
                  tabBar.currentIndex = 0;
                  event.accepted = true;
                  return;
                }

                if (!currentItem)
                  return;

                if (event.key === Qt.Key_Enter || event.key === Qt.Key_Return) {
                  currentItem.activate();
                  event.accepted = true;
                }
              }

              Menu {
                id: templateProjectsMenu

                property int templateIndex: 0
                property bool templateDeletable: false

                background: Rectangle {
                  implicitWidth: 200
                  implicitHeight: templateProjectsMenu.Material.menuItemHeight
                  radius: templateProjectsMenu.Material.roundedScale
                  color: templateProjectsMenu.Material.dialogColor
                  border.color: templateProjectsMenu.Material.listHighlightColor
                  border.width: 1
                }

                MenuItem {
                  text: qsTr("Use Template")
                  onClicked: {
                    const delegate = templateProjectsListView.itemAtIndex( templateProjectsMenu.templateIndex );
                    if ( delegate )
                      delegate.activate();
                  }
                  background: Rectangle {
                    implicitWidth: 200
                    implicitHeight: parent.Material.menuItemHeight
                    color: parent.highlighted ? parent.Material.listHighlightColor : "transparent"
                  }
                }

                MenuItem {
                  text: qsTr("Delete Template…")
                  enabled: templateProjectsMenu.templateDeletable
                  visible: enabled
                  height: enabled ? implicitHeight : 0
                  onClicked: {
                    welcomeScreenController.removeTemplateProject(templateProjectsMenu.templateIndex)
                  }
                  background: Rectangle {
                    implicitWidth: 200
                    implicitHeight: parent.Material.menuItemHeight
                    color: parent.highlighted ? parent.Material.listHighlightColor : "transparent"
                  }
                }
              }
            }
          }
        }

        ColumnLayout {
          id: welcomeNewsLayout
          Layout.maximumWidth: parent.width * 0.52
          Layout.fillWidth: true
          Layout.fillHeight: true
          spacing: 12
          visible: !welcomeScreen.narrowLayout

          RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
              Layout.fillWidth: true
              text: newsSwitch.checked && newsListView.count != 0 ? qsTr("Latest news") : qsTr("Welcome to QGIS!")
              font.pointSize: titleFontSize
              font.bold: true
              color: "#ffffff"
              elide: Text.ElideRight
            }

            BusyIndicator {
              Layout.preferredWidth: 28
              Layout.preferredHeight: 28
              running: newsFeedParser.isFetching
            }

            Rectangle {
              id: newsSwitchBackground
              Layout.rightMargin: 12
              Layout.preferredWidth: newsSwitchText.width + 40
              height: 28
              radius: 14

              gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop {
                  position: 0.0
                  color: newsSwitch.checked ? "#589632" : "#333333"
                }
                GradientStop {
                  position: 1.0
                  color: newsSwitch.checked ? "#93b023" : "#ffffff"
                }
              }

              Text {
                id: newsSwitchText
                x: newsSwitch.checked ? 10 : parent.width - width - 10
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("News")
                font.pointSize: tinyFontSize
                font.bold: true
                color: newsSwitch.checked ? "#ffffff" : "#666666"
              }

              Rectangle {
                id: switchHandle
                width: 22
                height: 22
                radius: 11
                color: "#ffffff"
                anchors.verticalCenter: parent.verticalCenter
                x: newsSwitch.checked ? parent.width - width - 3 : 3

                Behavior on x {
                  NumberAnimation {
                    duration: 150
                  }
                }
              }

              MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                  newsFeedParser.enabled = !newsFeedParser.enabled
                  if (newsFeedParser.enabled) {
                    newsFeedParser.fetch();
                  }
                }
              }

              Switch {
                id: newsSwitch
                visible: false
                checked: newsFeedParser.enabled
              }
            }
          }

          ScrollView {
            id: welcomeView
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !newsSwitch.checked || newsListView.count == 0
            contentWidth: welcomeLayout.width
            contentHeight: welcomeLayout.height
            rightPadding: 12
            clip: true

            ScrollBar.vertical: CustomScrollBar {
              policy: ScrollBar.AsNeeded
              anchors.top: parent.top
              anchors.bottom: parent.bottom
              anchors.right: parent.right
            }
            
            ColumnLayout {
              id: welcomeLayout
              width: welcomeNewsLayout.width - welcomeView.rightPadding
              spacing: 12

              Rectangle {
                Layout.preferredWidth: parent.width
                Layout.preferredHeight: welcomeDescription.contentHeight + 32
                radius: 6
                color: "#ffffff"

                Text {
                  id: welcomeDescription
                  anchors.fill: parent
                  anchors.margins: 16
                  text: qsTr("The free and open-source geographic information system that empowers users worldwide to create, edit, visualize, analyze, and share geospatial data. Whether you're a beginner or a seasoned GIS expert, QGIS gives you the tools to turn spatial data into impactful maps and insights. Join our vibrant global community and start exploring the world through the power of open-source geospatial technology.")
                  font.pointSize: smallFontSize
                  color: "black"
                  wrapMode: Text.WordWrap
                  lineHeight: 1.3
                }
              }

              Rectangle {
                Layout.preferredWidth: parent.width
                Layout.preferredHeight: stayUpdateLayout.childrenRect.height + 32
                radius: 6
                color: "#ffffff"
                visible: !newsSwitch.checked

                ColumnLayout {
                  id: stayUpdateLayout
                  anchors.fill: parent
                  anchors.margins: 16
                  spacing: 10

                  Text {
                    text: qsTr("Stay up to date!")
                    font.pointSize: normalFontSize
                    font.bold: true
                    color: "black"
                  }

                  Text {
                    Layout.fillWidth: true
                    text: qsTr("Would you like to enable the QGIS news feed to stay updated on new features, releases, and community highlights?")
                    font.pointSize: smallFontSize
                    color: "black"
                    wrapMode: Text.WordWrap
                  }

                  Rectangle {
                    width: enableNewsText.implicitWidth + 24
                    height: 24 * layoutSizeFactor
                    radius: height / 2
                    color: "transparent"
                    border.width: 1
                    border.color: "#93b023"

                    Text {
                      id: enableNewsText
                      anchors.centerIn: parent
                      text: qsTr("Enable news feed")
                      font.pointSize: tinyFontSize
                      color: "black"
                    }

                    MouseArea {
                      anchors.fill: parent
                      cursorShape: Qt.PointingHandCursor
                      hoverEnabled: true
                      onClicked: {
                        newsFeedParser.enabled = true;
                        newsFeedParser.fetch();
                      }
                    }
                  }
                }
              }
            }
          }

          ListView {
            id: newsListView
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12
            clip: true
            visible: newsSwitch.checked

            model: newsFeedModel

            delegate: NewsCard {
              radius: 6
              width: newsListView.width - 12
              title: Title
              description: Content
              imageSource: ImageUrl
              showCloseButton: true
              showLink: Link != ""

              onReadMoreClicked: {
                Qt.openUrlExternally(Link);
              }
              
              onCloseClicked: {
                newsFeedParser.dismissEntry(Key);
              }
            }

            ScrollBar.vertical: CustomScrollBar {
              policy: ScrollBar.AsNeeded
            }
          }
        }
      }

      Rectangle {
        width: parent.width
        height: 1
        color: "#566775"
        anchors {
          bottom: footer.top
          left: parent.left
          right: parent.right
          leftMargin: 28
          rightMargin: 28
        }
      }

      FooterBar {
        id: footer
        anchors {
          left: parent.left
          leftMargin: 28
          right: parent.right
          rightMargin: 28
          bottom: parent.bottom
          bottomMargin: 0
        }
        height: mainCard.tinyHeight ? 0 : implicitHeight

        onSupportClicked: {
          Qt.openUrlExternally("https://www.qgis.org/funding/donate/")
        }

        onWebsiteClicked: {
          Qt.openUrlExternally("https://www.qgis.org/")
        }
      }
      
      RoundButton {
        id: closeButton
        anchors{
          top: parent.top
          right: parent.right
          margins: 5
        }
      
        background: Rectangle {
          implicitWidth: closeButton.Material.buttonHeight
          implicitHeight: closeButton.Material.buttonHeight

          radius: closeButton.radius
          color: closeButton.Material.buttonColor(closeButton.Material.theme, closeButton.Material.background,
              closeButton.Material.accent, closeButton.enabled, closeButton.flat, closeButton.highlighted, false)

          Rectangle {
            width: parent.width
            height: parent.height
            radius: closeButton.radius
            visible: enabled && (closeButton.hovered || closeButton.visualFocus)
            color: "#33ffffff"
          }

          Rectangle {
            width: parent.width
            height: parent.height
            radius: closeButton.radius
            visible: closeButton.down
            color: "#33ffffff"
          }
        }

        flat: true
        icon.source: "images/close.svg"
        icon.color: "white"
        icon.width: 20
        icon.height: 20
        onClicked: {
          welcomeScreenController.hideScene();
        }
      }
    }

    UpdateNotificationBar {
      id: pluginsUpdateBar
      Layout.fillWidth: true
      Layout.preferredHeight: 54
      radius: mainCard.radius
      visible: false
      color: "#ed7913"

      onInstallClicked: {
        visible = false;
        welcomeScreenController.showPluginManager();
      }
    }

    UpdateNotificationBar {
      id: qgisUpdateBar
      Layout.fillWidth: true
      Layout.preferredHeight: 54
      radius: mainCard.radius
      visible: false
      color: mainCard.color

      onInstallClicked: {
        Qt.openUrlExternally("https://download.qgis.org/")
      }
    }
  }
  
  DropArea {
    anchors.fill: parent

    onDropped: drop => {
      let formatsData = {};
      for(const format of drop.formats) {
        formatsData[format] = drop.getDataAsArrayBuffer(format);
      }
      welcomeScreenController.forwardDrop(drop.text, drop.urls, formatsData);
    }
  }
  
  Connections {
    target: welcomeScreenController
    
    function onNewVersionAvailable(versionString) {
      qgisUpdateBar.message = qsTr("QGIS %1 is out!").arg(versionString);
      qgisUpdateBar.visible = true;
    }
    
    function onPluginUpdatesAvailable(plugins) {
      pluginsUpdateBar.message = qsTr("The following plugin(s) have available updates: %1", "", plugins.length).arg(plugins.join(", "));
      pluginsUpdateBar.visible = true;
    }

    function onWelcomeScreenShown() {
      tabBar.focusCurrentList();
    }
  }

  Component.onCompleted: {
    tabBar.currentIndex = recentProjectsListView.count > 0 ? 0 : 1;
    if (newsFeedParser.enabled) {
      newsFeedParser.fetch();
    }
  }
}
