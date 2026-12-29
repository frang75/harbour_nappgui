# NAppGUI designer

* [Designer overview](#designer-overview)
* [Build Designer](#build-designer)
* [Inspect the demo forms](#inspect-the-demo-forms)
* [Create a new form](#create-a-new-form)
    - [Space subdivision. Adding cells](#space-subdivision-adding-cells)
    - [Adding widgets](#adding-widgets)
    - [Margins, alignments and sizes](#margins-alignments-and-sizes)
* [Simulate Forms](#simulate-forms)
* [Add/remove columns](#addremove-columns-and-rows)
* [Promote cells](#promote-cells)
    - [Wrap a cell](#wrap-a-cell)
    - [Reduce a layout](#reduce-a-layout)
* [Embedded layouts](#embedded-layouts)
    - [Insert an embedded layout](#insert-an-embedded-layout)
    - [Edit an embedded layout](#edit-an-embedded-layout)
    - [Rename and delete embedded forms](#rename-and-delete-embedded-forms)
    - [Files at run time](#files-at-run-time)
* [Radio groups](#radio-groups)
* [Select, Cut, Copy, Paste, Delete](#select-cut-copy-paste-delete)
* [Cell names](#cell-names)
* [Undo, Redo](#undo-redo)
* [Duplicate forms](#duplicate-forms)
* [Save, Export](#save-export)
* [Resizable Forms](#resizable-forms)
* [Property editor list](#property-full-list)
    - [Color properties](#color-properties)
    - [Font properties](#font-properties)
    - [Layout properties](#layout-properties)
    - [Cell properties](#cell-properties)
    - [Embedded layout properties](#embedded-layout-properties)
    - [Push Button properties](#push-button-properties)
    - [Check Box properties](#check-box-properties)
    - [Radio Button properties](#radio-button-properties)
    - [Tool Button properties](#tool-button-properties)
    - [Label properties](#label-properties)
    - [Edit Box properties](#edit-box-properties)
    - [Combo Box properties](#combo-box-properties)
    - [Text View properties](#text-view-properties)
    - [List Box properties](#list-box-properties)
    - [PopUp Button properties](#popup-button-properties)
    - [Table View properties](#table-view-properties)
    - [Image View properties](#image-view-properties)
    - [Date View properties](#date-view-properties)
    - [Custom View properties](#custom-view-properties)
    - [Scroll View properties](#scroll-view-properties)
    - [Horizontal Slider properties](#horizontal-slider-properties)
    - [Vertical Slider properties](#vertical-slider-properties)
    - [Progress Bar properties](#progress-bar-properties)
    - [Horizontal Line properties](#horizontal-line-properties)
    - [Vertical Line properties](#vertical-line-properties)

NAppGUI Designer is a visual tool for creating user interfaces (forms) graphically and interactively. These forms will be saved in files that can be loaded at runtime from Harbour, using HBNAP. It has been developed using NAppGUI-SDK and the forms it generates also use NAppGUI to run within the final application (https://nappgui.com).

## Designer overview

In principle, the appearance of the application is very similar to that of other similar tools (QTDesigner, for example). In the central part we will have the design area where we view the form under construction. On the left we have a list of files and a widget selector. On the right we have the object inspector and the properties editor. At the top we will see the typical toolbar for file management and a status bar at the bottom.

![designer](./images/designer.png)

## Build Designer

Designer is distributed as part of GTNAP, so you don't have to do anything special to compile it, just run the build script in `contrib\gtnap`. More information in [Build GTNAP](../Readme.md#build-gtnap)

```
cd contrib/gtnap

:: Windows MinGW
build.bat -b [Debug|Release] -comp mingw64

:: Linux/macOS
bash ./build.sh -b [Debug|Release]
```
The application executable can be found at `build/[Debug|Release]/bin/napdesign`, just run it.

## Inspect the demo forms

The first time the application starts we will have a blank drawing area and all the buttons are off. To make a first contact, it is recommended to open the example forms. Designer loads all existing ones in the same folder. Click `Open Forms` button (📝) and select `/contrib/gtnap/tests/cuademo/forms`. We can see the current folder path by placing the mouse over the icon. By clicking on any file, we will select it and see it in the drawing area.

![openfolder](./images/openfolder.png)

## Create a new form

> **Important:** NAppGUI is based on the concept of Layout (GridLayout in QtDesigner) which will divide the space into a grid of **ncols** x **nrows** cells. The difference with other SDKs is that NAppGUI **does not support floating elements**. All widgets must be inside a cell in a layout. As we will see below, the main advantage of this `Layout->Sublayout->Cell->Widget` relationship is that **it is not necessary to set the frame** (position and size) of each element, since it will be automatically calculated by NAppGUI based on the native API (Win32, GTK, Cocoa).

Press `[Add new form]`, set the name and description. You will see in the canvas area that a small form has been created with a blank interior region. This is the first cell (or root cell) where we can place a single widget.

![newform](./images/newform.png)

![newform2](./images/newform2.png)

Before starting to place components, we will have to think about the structure of the form. The ideal is to make a small sketch on paper or a mental diagram. As a first example, let's recreate the `Company_detail` form.

![firstform](./images/first_form.png)

### Space subdivision. Adding cells

Looking at our form to replicate, we identify a vertical organization composed of three areas: Toolbar, Data Entry and Action Buttons. We create this structure with 3 cells.

* Click _Vertical Layout_ in the _Widget Selector_. This will mark the widget.

* Click inside the only cell within the form on the canvas. A box will appear where we indicate 3 rows.

    ![subdiv1](./images/subdivision1.png)

    ![subdiv2](./images/subdivision2.png)

Our initial root cell has become a stack of three vertical cells. We continue creating spaces for the toolbar.

* Click _Horizontal Layout_ in the _Widget Selector_.

* Click inside the TOP cell within the form on the canvas. A box will appear where we indicate 8 columns.

    ![subdiv3](./images/subdivision3.png)

    ![subdiv4](./images/subdivision4.png)

For the central data area we will need a 2x6 cell grid.

* Click _Grid Layout_ in the _Widget Selector_.

* Click inside the MIDDLE cell within the form on the canvas. A box will appear where we indicate 2 columns and 6 rows.

    ![subdiv5](./images/subdivision5.png)

    ![subdiv6](./images/subdivision6.png)

Since we are only going to place one button in the Action Buttons area (bottom area), it is not necessary to continue subdividing the form space.

### Adding widgets

Once we have the structure of the form, we are going to add the widgets, starting with the toolbar.

* Click _Tool button_ in the _Widget Selector_.

* Click in the top-left cell. A box will appear.

* Click `Load icon` button and select `contrib/gtnap/test/cuademo/forms/icons/salvar.png`.

    ![widget1](./images/widgets1.png)

    ![widget2](./images/widgets2.png)

    ![widget3](./images/widgets3.png)

> **Important:** As you can see, when you add widgets to the cells, they are resized to accommodate the control (the toolbutton image in this case). This resizing propagates recursively to the rest of the neighboring cells, affecting the total size of the form.

> **Important:** When we associate resources to controls (mostly images) the relative path from the location of the form to the location of the resource is stored (`/icons/salvar.png` in this case).

* We repeat the process for the remaining seven buttons on the toolbar.

    ![widget4](./images/widgets4.png)

* We continue through the entry data area. Click on _Label_ in the _Widget Selector_.

* Click on the free upper right cell. In the text box we type `Inclusão de empresa`.

    ![widget5](./images/widgets5.png)

    ![widget6](./images/widgets6.png)

* We repeat the operation for the rest of the texts in the left column:

    - `Unidade Federativa`.
    - `Código da empresa`.
    - `Nombre da cidade`.
    - `Código da entidade`.
    - `Unidade gestora centralizadora`.

    ![widget7](./images/widgets7.png)

* Now let's add the text editing boxes and combo box. Click on _Combo Box_ in the _Widget Selector_.

* Click on the free cell at the top right.

* We select a size of 100px for the combo.

    ![widget8](./images/widgets8.png)

    ![widget9](./images/widgets9.png)

* Now, click _Edit Box_ in the _Widget Selector_.

* Click on the free upper right cell.

* We select a size of 60px.

    ![widget10](./images/widgets10.png)

    ![widget11](./images/widgets11.png)

> **Important:** We see that, although we have indicated 60px, the Edit Box measures 100px. This is because, by default, the cell containing an Edit Box has horizontal expansion by default. We will return to this later.

* We finish the text input block:

    - `Nombre da cidade`: Combo Box 100px.
    - `Código da entidade`: Edit Box 50px.
    - `Unidade gestora centralizadora`: Edit Box 300px.

    ![widget12](./images/widgets12.png)

> **Important:** As we have already indicated, despite having introduced different measurements, all text controls have been expanded horizontally to the width of the width (300px).

* To finish, let's add the push button. Click _Push Button_ on the _Widget Selector_.

* Click on the bottom empty cell.

* In the dialog we write `F2 = Save` as the button text.

    ![widget13](./images/widgets13.png)

    ![widget14](./images/widgets14.png)

> **Important:** Buttons (and other text-based controls, such as _Label_) are automatically sized based on the text they contain. However, Push Button cells also expand automatically.

* We have already completed the basic layout of the form. If we press the button (🔝) `Simulate Form` we can launch the form.

    ![widget15](./images/widgets15.png)

### Margins, alignments and sizes

While our form is fully functional, it is not very aesthetic. Let's give it some formatting to improve its appearance.

* We start by aligning the Toolbar to the left. We click on the first button of the toolbar on the canvas.

* After clicking, the _Object inspector_ provides us with the "path" from the main layout to the toolbutton, passing through the hierarchy of intermediate sublayouts. Each row is a single object: the main layout, a sublayout or a widget.

* Click on `layout2` which identifies the cell that contains the entire _Horizontal Grid_ of the toolbar.

* In _Property Editor_ `Cell Properties`, `HAling::Left`.

    ![format1](./images/format1.png)

    ![format2](./images/format2.png)

    ![format3](./images/format3.png)

> **Important:** The _Horizontal Grid_ containing the buttons can exactly calculate its dimensions based on the widgets it contains. But since the form has been widened underneath, it expands (default behavior) leaving an unwanted separation between buttons. What we have done is identify this cell (which contains the entire _Horizontal Layout_) with left alignment.

* Let's do something similar with the text controls. Click on the first _Combo Box_.

* In _Property Editor_ `Cell Properties`, `HAling::Left`.

    ![format4](./images/format4.png)

    ![format5](./images/format5.png)

* Now we see the original size that we assigned to the control (100 px), before it was expanded.

* We set `HAling::Left` for all text controls and for the _Push Button_.

    ![format6](./images/format6.png)

> **Important:** The last _Edit Box_ (`Unidade gestora centralizada`), being the widest (300px), it does not matter whether we select `Left` or `Justify` alignment. We will obtain the same effect.

* Let's now work on the margins and spacing of the interior data area.

* Click on the _Label_ `Inclusão de empresa`. Then click on the _Object Inspector_ on the item `layout3` (_Grid Layout 2x6_). With this we will have the 2x6 Grid Layout in _Property Editor_: the `Cell properties` of the cell that contains it, followed by its `Layout properties`, `Column properties` and `Row properties`.

    ![format7](./images/format7.png)

* In _Layout Properties_ set `10` in the `Left` and `Right` fields. We observe that a separation of 10px is established on both sides of the 2x6 _Grid_.

    ![format8](./images/format8.png)

> **Important:** By setting the margins the entire form has grown, since otherwise it is impossible to guarantee the size restrictions of widgets and spaces.

* We continue in _Layout Properties_ of the 2x6 Grid. We select `Column 0` and then `Right 10`. This will establish a separation between columns 0 and 1 of the grid (the _Label_ and _Edit/Combo Box_).

    ![format9](./images/format9.png)

* In the same way, in _Layout Properties_ of the 2x6 Grid, we select `Row 0` and then `Bottom 3`. We repeat for `Row 1`, `Row 2`, `Row 3` and `Row 4`.

    ![format10](./images/format10.png)

> **Important:** We will not be able to set the `Right/Bottom` properties of the last `Column/Row` of the layout. Interior margins are not considered. Use the `Right/Bottom` properties of the layout.

* Now we are going to leave some space between the 2x6 Grid and the Toolbar and the action button. We could do it perfectly using the `Top/Bottom` properties of the _Layout Properties_, but we are going to do it another way.

* Click on any control on the form. In _Object Inspector_ select `layout1` (_Vertical Layout 1x3_). This is the layout that contains the stack with the three parts of the form (toolbar, edit area and button area). Now we go to `Row 0` and `Bottom 10`. We see the separation between the first two cells of the main stack.

    ![format11](./images/format11.png)

* After `Row 1` and `Bottom 30`. We see a larger space between the edit area and the button area.

    ![format12](./images/format12.png)

* Finally, we are going to give a small left-bottom separation to the action button, since it has remained very close to the edge of the window. Because the button has been linked directly to the last cell of the _Vertical Grid_ we do not have the margin properties of a sublayout (Layout left margin and others). We will, therefore, use the interior padding, which are properties of each cell.

* Click on the action button `F2 = Salvar`.

* In _Property Editor_, `Cell properties`. After `Left: 10`, `Bottom: 10`.

    ![format13](./images/format13.png)

> **Important:** We can achieve the same visual results with different combinations of Layout margins and Cell paddings.

> **Important:** Layout margins properties are available in both the main layout (grid) and sublayouts (subgrids).

![margins](./images/layout_cell_margins.png)

## Simulate Forms

* As we have already seen in previous steps, we can interact with the form under construction, at any time, using the `Simulate Form` (🔝) button or menu option.

    ![simulate1](./images/simulate1.png)

## Add/remove columns and rows

The number of columns/rows available in each layout/grid are defined at creation time using the _Horizontal Layout_, _Vertical Layout_, _Grid Layout_ widgets. However, we may need to add or remove columns/rows later.

* Select the central 2x6 layout (`layout3`) in the _Object Inspector_.

* In `Column properties` select column 1.

* Press the button ![rcol](images/rcol16.png): _Insert new column at right of current column_.

* You will see how a new column with 6 vertical cells appears to the right of the layout.

    ![add](./images/addcolsrows1.png)

* You can also delete an entire column from the layout by pressing the ![dcol](images/dcol16.png): _Delete current column_ button. For example, column 0 (the one with text labels).

    ![del1](./images/delcolsrows1.png)

    ![del2](./images/delcolsrows2.png)

> **Important:** The process of adding/removing rows works exactly the same as in the case of columns.

> **Important:** When a row/column is deleted, all widgets/sublayouts of the deleted cells are lost. If we have done it accidentally, we can recover them with `Undo`.

## Promote cells

It is possible that, during the useful life of the form, we need to make changes to its structure that cannot be implemented by adding columns or rows to the layouts. Let's imagine that we want to add an image to the left of the data area. In our general structure of 3 vertical cells, we occupy the center cell with a 2x6 layout with the data area. If we add a column to the left, said column will have 6 cells and not one to place the image, which is what we are looking for.

**Promoting a cell** replaces it with a new 2x1 (left/right) or 1x2 (top/bottom) layout, moving the cell to one side and leaving a free cell on the other. It works with any cell: with a widget, with a sublayout or empty. We will see it better with an example.

* Select the central 2x6 layout (`layout3`) again.

* In `Cell properties`, press the button ![promote](images/promote_right16.png) _Promote this cell to a right cell_.

* You will see a cell appear on the left.

* Select `Image View` in the _Widget Selector_.

* Click on the new cell.

* In the box press the [...] icon to select an image and then [Ok].

    ![promote1](./images/promote1.png)

    ![promote2](./images/promote2.png)

    ![promote3](./images/promote3.png)

    ![promote4](./images/promote4.png)

What has really happened is that the cell `layout3` has been replaced by a new 2x1 layout, moving the 2x6 layout to the right cell and leaving the left cell free. In this free cell, you could add a new sublayout, instead of a widget if the situation requires it.

* The promoted cell remains the same cell: its content, its name and all its properties (alignment, padding, tabstop, widget properties) are moved to the new location. The forms code that accesses the cell by its name does not need to be changed.
* The cell that now contains the new layout receives a new automatic name.
* Promoting an empty cell is a quick way to split it while building the skeleton of the form.

> **Important:** The main layout is not contained in any cell, so it is promoted from `Layout properties` (the `Promote` buttons only appear there when `Main` is selected). A new main layout is created, moving the current one to the left, right, top or bottom cell.

### Wrap a cell

The button ![promote_cell](images/promote_cell16.png) _Wrap this cell in a new single-cell layout_ replaces the cell with a new 1x1 layout that contains it, without leaving any free cell. It is useful to give a cell the properties that only layouts have, such as margins, border, background or group. For example, to draw a group box around a single widget:

* Select the cell and press ![promote_cell](images/promote_cell16.png) in `Cell properties`. The new layout is selected.

* In `Layout properties` check `Group`, write the title and set some margins.

As in the rest of promotions, the cell keeps its name, content and properties. It also works with the main layout.

### Reduce a layout

The button ![reduce_layout](images/reduce_layout16.png) _Replace this layout with its only cell_ is the opposite operation: it removes a 1x1 layout and puts its only cell in its place. It is useful to remove the levels that are no longer needed, for example after deleting the free column created by a promotion.

* The inner cell keeps its name, content and properties.
* The properties of the removed layout (margins, group, border, background, sizes) and those of the cell that contained it (name, alignment, padding) are lost. They can be recovered with `Undo`.
* The button is only enabled in 1x1 layouts. The main layout can be reduced only if its cell contains a sublayout, which becomes the new main layout.

> **Important:** If the Harbour code uses the name of the cell that contained the layout, it will stop finding it.

## Embedded layouts

An embedded layout is a cell that shows the content of another form. The form is not copied: the cell only stores a reference to its `*.nfm` file. If we edit the original form, all the forms that embed it are updated. The typical case is a toolbar shared by several forms, but it can also be used to repeat the same group of fields (an address, for example) within a form.

You have an example in `Embedded_layouts`, in the [demo forms](#inspect-the-demo-forms) folder. It embeds the `Toolbar` form once and the `Address` form twice.

### Insert an embedded layout

* Create the form to be embedded, like any other form, and save it. It must be in the same folder as the form that will contain it.

* In the form that will contain it, click ![elayout](images/elayout16.png) _Embedded Layout_ in the _Widget Selector_ and then click on an empty cell.

* Select the form in the dialog and press [Ok].

The list does not show the forms that can't be embedded: the current form, those that contain it (directly or through other forms), those that have never been saved and those that can't be read. An embedded form can contain, in turn, other embedded layouts.

### Edit an embedded layout

The embedded content is shown in the canvas and in the simulation. Its cells can be selected, by clicking on them or in the _Object Inspector_, and copied, but not edited: their properties are shown disabled in the _Property Editor_. To change them, edit and save the original form.

The cell that contains the embedded layout belongs to the current form, so its properties (name, alignment, padding, etc.) can be edited as usual. If the content fills the cell completely, select it in the _Object Inspector_.

> **Important:** Embedded layouts are always read from disk. Changes in the original form are not visible in the forms that contain it until they are saved with `Save all forms`.

If the embedded form can't be read (it does not exist, is corrupt or was created with a newer version), a red box with its name is shown instead. The reference is not lost: restore the file or select another form in [Embedded layout properties](#embedded-layout-properties).

### Rename and delete embedded forms

* **Rename:** If the form is embedded in others, a dialog shows which ones. By pressing [OK], the form is renamed and the references of those forms are updated and written to disk. Their other unsaved changes are kept, but not written. By pressing [Cancel] nothing is changed.

* **Delete:** A form embedded in others can't be deleted. A dialog shows which forms contain it. Remove those embedded layouts first and save the changes.

> **Important:** This only works when renaming or deleting from the Designer. If the file is renamed or deleted outside of it, the forms that embed it will no longer find it.

### Files at run time

All the embedded `*.nfm` files must be distributed with the application, in the same folder as the form that contains them. If any of them is missing, the form is not loaded. See [HBNAP_FORMS_LOAD](./HBNAP.md#hbnap_forms_load).

To access the embedded cells from Harbour, see [Embedded layouts](./HBNAP.md#embedded-layouts) in HBNAP.

> **Important:** The forms saved with this version of the Designer, even without embedded layouts, can't be opened by applications built with a previous version of GTNAP. Rebuild the application before distributing them.

## Radio groups

Radio Buttons only make sense when they are in a group, since only one element in each group can be selected. In NAppGUI the groups are formed at the Layout level, that is, all the Radio Buttons that are in the same sublayout will belong to the same RadioGroup.

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/button.html#h1).

* Create a new form from scratch.

* Create a 2x4 layout and place a Radio Button in each cell.

* Don't worry about the format/margins. It is only as an example.

* If we press `Simulate Form` (🔝) you will see that the 8 radios belong to the same group, being in the same layout.

    ![radio1](./images/radiogroup1.png)

* Create another form from scratch.

* Create a 2x1 layout and then two 1x4s in each of the cells.

* Add the radio buttons and simulate the new form. You will see that we now have two groups of options as the numbers and colors are linked to two different sublayouts.

    ![radio2](./images/radiogroup2.png)

## Select, Cut, Copy, Paste, Delete

By pressing `Select` (![select](images/cursor16.png)) in the _Widget Selector_ and clicking on any cell on the canvas, the _Object Inspector_ will reflect the path from the main layout to the selected cell, with one row per object. For example, by clicking on the last Edit Box.

* `Main`: Main layout 1x1. It is not contained in any cell, so it has no name.
* `layout1`: Cell (0,0) in `Main`, which contains the Vertical layout 1x3.
* `layout3`: Cell (0,1) in `layout1` (middle cell), which contains the Grid layout 2x6.
* `edit3`: Selected EditBox cell.

When a sublayout is selected, the _Property Editor_ shows `Cell properties` followed by `Layout properties`, `Column properties` and `Row properties`, in the same way that a widget shows `Cell properties` followed by its own properties. When `Main` is selected, only the layout properties are shown. In the "Layout design view", the column and row of the child cell that continues the path are highlighted (`Col i`, `Row j`) inside the selected layout. Clicking on a layout margin in the canvas automatically opens the related drawer (`Layout properties`, `Column properties` or `Row properties`).

![select1](./images/select1.png)

Now we can select in _Object Inspector_ any object on the path from the main layout to the widget. From a selection we can use any standard clipboard operation:

* Cut (![cut](images/cut16.png)). Copies the selection content to the clipboard and deletes the selection. It has no effect if nothing is selected or an empty cell is selected.

* Delete. Pressing the [Del] key will delete the selection without first copying the content to the clipboard.

* Copy (![copy](images/copy16.png)). Copy content of selection to clipboard. It has no effect if nothing is selected or an empty cell is selected.

* Paste (![paste](images/paste16.png)). Paste the contents of the clipboard. It only works if we have an empty cell selected.

Let's see this working with an example:

* Select in the _Object Inspector_ `layout3` (_Grid Layout 2x6_), then `Edit->Copy`.

* Now in `Cell properties` press `Promote Left`. A free cell will appear to the right.

* Click on the new cell and then `Edit->Paste`. You will notice that an exact copy of the entire layout (2x6) has been made in the new cell.

    ![copy1](./images/copy1.png)

    ![copy2](./images/copy2.png)

    ![copy3](./images/copy3.png)

    ![copy4](./images/copy4.png)

## Cell names

Each cell has a name, which is used to locate it at run time (from Harbour code using HBNAP). The main layout has no name, since it is not contained in any cell. Sublayouts have no name of their own either: they are identified by the name of the cell that contains them.

By default, the Designer assigns automatic names based on the content of the cell:

* Empty cells are named `empty` (without numeric suffix). There can be many cells with this name.
* Cells with content are named with the widget type and a number: `label1`, `edit2`, `check1`, `layout3`, `embed1`, etc. The number is the first one not used in the form, including the cells of its embedded layouts.
* The automatic name changes if the content of the cell changes. For example, when deleting the widget the cell returns to `empty`, and when adding a different widget it receives a new name.
* The dialog that appears when adding a widget already shows the name that the cell will receive.

When we write a name in `Cell properties` it becomes a user name, which is kept even if the content of the cell changes. If we delete the name (empty text), the cell returns to its automatic name.

> **Important:** To access a cell from code, give it a user name. Automatic names may change when editing the form (deleting, pasting or replacing widgets), so code using them could stop working without notice.

* The dot (`.`) can't be used in a name. It is reserved to separate the levels of a qualified name, like `billing.city_edit`. See [Cell names in HBNAP](./HBNAP.md#cell-names).
* Duplicated names are allowed, but they are shown in red in the _Object Inspector_ and in the `Name` field. The tooltip shows the path of the first cell with the same name, for example `Duplicated name: layout2.city`.
* A cell is also shown in red if its name is used inside an embedded layout. The names of two embedded layouts are not compared with each other, since their cells can be accessed by qualified names.
* When pasting, cells with automatic names receive new names. Cells with user names keep them, unless they clash with an existing name; in that case they receive an automatic name.
* Forms created with previous versions of the Designer keep all their names (`cell0`, `cell1`, ...) as user names. The automatic naming only applies to new cells. To use it in an existing cell, delete its name.

## Undo, Redo

Each editing operation performed on a form is stored in an undo stack. We can reverse any action by pressing `[Ctrl+Z]` (Undo) or redo it `[Ctrl+Y]`(Redo). We also have buttons available in the toolbar or options in the Edit menu.

![undo1](./images/undo1.png)

> **Important:** Each form manages its own Undo/Redo stack. We can change the form in the editor, go back to the original form and perform Undo/Redo.

> **Important:** The moment we edit any property from the editor, we will lose the Redo stack. We will only be able to perform Undo operations.

## Duplicate forms

Press `[Duplicate form]` in the toolbar (or `File->Duplicate form`) to create a copy of the active form. The new form is named `<name>_copy` and is inserted in the _Forms list_ just below the original, with the same content and description as the original, including any unsaved changes. The copy is not written to disk until we use `Save all forms`. If a form called `<name>_copy` already exists, the next free name will be used: `<name>_copy2`, `<name>_copy3`, ... The option is disabled when there is no active form.

## Save, Export

When editing any form just read from disk, a check will appear in the _Forms list_ indicating that there are unsaved changes. If we try to close the application with changes to any form, we will be notified through a dialog box. We can save the changes using the `File->Save all forms` menu or with the corresponding button in the toolbar.

![save1](./images/save1.png)

![save2](./images/save2.png)

## Resizable Forms

NAppGUI is prepared to support resizing of forms and windows. All calculation is done within the `layout.c` module of the SDK. If we want to see the behavior of our design in resizable windows, click the (![resize](./images/resize16.png)) `Simulate resizable form` icon. In our example case, we can see that the form does not behave as we would expect. By default, NAppGUI distributes the excess space proportionally between rows and columns.

![resize1](./images/resize1.png)

Although this form is not intended to be sizable, we are going to look for a better effect. In the vertical, we want it to only expand the button area, leaving the toolbar area and the data area fixed.

* We select `layout1` (_Vertical Layout_) in the _Object Inspector_.

* We go to `Row 2` and press the ![rowexp](./images/rowexp16.png) `Mark/unmark this row as expandable` button. What this causes is that only the third vertical cell (the one containing the button) expands horizontally.

* Finally we select the `F2 = Save` button and in `Cell properties` we mark `VAlign: Top`. With this we force the button to always be aligned to the top edge of the 3rd vertical cell.

* The behavior in the vertical has improved, but we would have a better effect if there was some type of view: TextView, ImageView, TableView, etc.

    ![resize2](./images/resize2.png)

    ![resize3](./images/resize3.png)

    ![resize4](./images/resize4.png)

* In the case of horizontal, we select `layout3` (_Grid Layout 2x6_) in the _Object Inspector_.

* In `Column 1`, we mark the ![colexp](./images/colexp16.png) button to indicate that only column 1 will be dimensionable, leaving column 0 (the one with the texts) fixed.

* Finally we select the Edit Box and Combo Box next to the labels `Nombre da cidade` and `Unidade gestora centralizadora`.

* In `Cell properties`, `HAling: Justify`. This will cause these edit boxes to no longer remain stuck to the left, but will expand to fill the entire width.

    ![resize5](./images/resize5.png)

    ![resize6](./images/resize6.png)

    ![resize7](./images/resize7.png)

Finally, an example of a form that is designed to be resizable.

![resize8](./images/resize8.png)

## Property full list

In the _Property Editor_ panel we can change the value of the element properties. Any changes will automatically be reflected in the canvas and simulation.

### Color properties

Color selection is present in different widgets. It is composed of a checkBox and two buttons:

- **Check:** If checked, the color selected by the user will be used. If unchecked, the system default color will be used.

- **Light:** User color button for light window environments (Light Mode). When you press it, a color selection window will appear.

- **Dark:** User color button for dark window environments (Dark Mode). When you press it, a color selection window will appear.

### Font properties

Like colors, the font selector can be present in different widgets. In general, it is not advisable to change the fonts of widgets, since we will move away from the rules and guides of the native window environment.

- **Font type:** Family selector. At the moment only two options:
    - **Regular:** System font (default).
    - **Monospace:** Monospaced font.

- **Font size:** Size (height) in pixels. If we select 0, the default size will be set.

- **Bold:** Check to select/deselect.

- **Italic:** Check to select/deselect.

- **Underline:** Check to select/deselect.

- **Strikeout:** Check to select/deselect.

### Layout properties

Layouts are rectangular grids (columns x rows) where we can place elements (widgets). More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/layout.html).

When a sublayout is selected, these properties are shown after the `Cell properties` of the cell that contains it. Layouts have no name of their own: a sublayout is identified by the name of its cell (see [Cell names](#cell-names)).

- **Top:** Top margin (in pixels).

- **Left:** Left margin (in pixels).

- **Bottom:** Bottom margin (in pixels).

- **Right:** Right margin (in pixels).

- **Taborder:** Columns/Rows. When we press [TAB] or [CAPS/TAB] the keyboard focus will move through the layout by rows or columns. It will only have an effect on _Grid Layout_ (m x n).

- **Border:** Layout border color. See [Color Properties](#color-properties).

- **Background:** Layout background color. See [Color Properties](#color-properties).

- **Group:** If we check, the typical border/background of GroupBoxes with native appearance will be drawn. Additionally, we can assign a title for the group. Typically, this option will flatten the previous Border/Background colors. It is advisable that these are unchecked.

- **Promote:** Only in the main layout. Creates a new main layout, moving the current one to the left, right, top or bottom cell, or [wrapping it](#wrap-a-cell). The last button [reduces the layout](#reduce-a-layout). See [Promote cells](#promote-cells). Sublayouts are promoted from `Cell properties`.

### Column properties (layout)

Within the layout we have the **Column** dropdown to select properties by column (0, m-1).

- **Right:** Inter-column space (in pixels). Disabled in the final column (`m`), because it is considered the right margin of the layout.

- **Width:** Forced column width. If it is `0` (default) the column will be automatically sized based on its components. <u>It is not recommended to use this value, except on special occasions</u>.

### Row properties (layout)

Within the layout we have the **Row** dropdown to select properties by row (0, n-1).

- **Bottom:** Inter-row space (in pixels). Disabled in the final row (`n`), because it is considered the bottom margin of the layout.

- **Height:** Forced row height. If it is `0` (default) the row will be automatically sized based on its components. <u>It is not recommended to use this value, except on special occasions</u>.

### Cell properties

For each interior element of a layout (cell), a series of properties are defined. More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/cell.html).

- **Name:** Cell name. Used to locate the cell (widget or sublayout) at run time. Leave it empty to get an automatic name. Duplicated names are shown in red. See [Cell names](#cell-names).

- **HAlign:** Horizontal alignment. Effective when the cell width is greater than the component size.

    * **Left:** Alignment to the left margin.

    * **Center:** Horizontally centered.

    * **Right:** Alignment to the right margin.

    * **Justify:** Horizontal expansion. The width of the element will be forced to the width of the cell.

- **VAlign:** Vertical alignment. Effective when the cell height is greater than the component size.

    * **Top:** Alignment to the top margin.

    * **Center:** Vertically centered.

    * **Bottom:** Alignment to the bottom margin.

    * **Justify:** Vertical expansion. The height of the element will be forced to the height of the cell.

- **Tabstop:** (On/Off). If `Off`, the cell will be discarded from the tablist, that is, it will not be selected when we navigate with the [TAB]/[CAPS-TAB] keyboard. By default `On`.

- **Visible:** (On/Off). If `Off`, the cell content (widget or sublayout) will be hidden in the final form and in the simulation. The cell keeps its space in the layout, so the form structure does not change. In the Designer canvas the content is not drawn either, but the cell can still be selected (and its content edited from the "Layout design view" or the Object Inspector). By default `On`.

- **Promote:** Replaces the cell by a new layout, moving the cell to the left, right, top or bottom, or [wrapping it](#wrap-a-cell). The last button [reduces the layout](#reduce-a-layout) contained in the cell. See [Promote cells](#promote-cells).

- **Top:** (padding). Inner separation between the top edge of the cell and the element (widget) (in pixels).

- **Left:** (padding). Inner separation between the left edge of the cell and the element (widget) (in pixels).

- **Bottom:** (padding). Inner separation between the bottom edge of the cell and the element (widget) (in pixels).

- **Right:** (padding). Inner separation between the right border of the cell and the element (widget) (in pixels).

### Embedded layout properties

Shown after the `Cell properties` of a cell that contains an [embedded layout](#embedded-layouts). The `Layout properties`, `Column properties` and `Row properties` of the embedded form are shown below, disabled.

- **Form:** Name of the embedded form. Press [...] to select another one.

### Push Button properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/button.html).

- **Text:** Text that will be displayed on the button.

- **Tooltip:** Text that will be displayed above the button when the mouse cursor is over it.

- **Width:** Forced button width. If `0` (default), the button will be automatically sized based on the text. It is not recommended to change this value.

- **HorzPad:** Inner separation between the horizontal border of the button and the text. If `-1` the default padding of each window manager will be left (recommended).

- **VertPad:** Inner separation between the vertical edge of the button and the text. If `-1` the default padding of each window manager will be left (recommended).

### Check Box properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/button.html).

- **Text:** Text that will be displayed to the right of the check box.

### Radio Button properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/button.html).

- **Text:** Text that will be displayed to the right of the radio.

### Tool Button properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/button.html).

- **Tooltip:** Text that will be displayed above the button when the mouse cursor is over it.

- **HorzPad:** Inner separation between the horizontal border of the button and the image. If `-1` the default padding of each window manager will be left (recommended).

- **VertPad:** Inner separation between the vertical edge of the button and the image. If `-1` the default padding of each window manager will be left (recommended).

- **Icon:** Relative path between the form location and the icon location. It cannot be changed directly, it is calculated based on the selected icon file. If we put the mouse over the button [...] we will see the complete relative path.

### Label properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/label.html).

- **Text:** Text displayed on the label.

- **Width:** Maximum width of the control. If it is `0` (default) the width of the control will be automatically calculated based on the text it contains.

- **Multiline:** If checked (true) the text will expand into several lines when reaching the maximum width (Width). Otherwise, the text will be cut off showing ellipses (...).

- **Align:** Horizontal interior alignment of the text, in case the Label control is wider than the text itself.

- **Color:** Text color. See [Color Properties](#color-properties).

- **Background:** Background color. See [Color Properties](#color-properties).

- **Font:** See [Font properties](#font-properties).

### Edit Box properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/edit.html).

- **TAlign:** Inside text alignment.

- **Width:** Default width of the text control. The height will be calculated automatically based on the window manager standards.

- **Passmode:** Indicates whether the control contains sensitive information. In this case it will not show the text but `(*****)`.

- **Autoselect:** Indicates whether the text will be automatically selected each time the control gains keyboard focus.

### Combo Box properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/combo.html).

- **TAlign:** Inside text alignment.

- **Width:** Default width of the text control. The height will be calculated automatically based on the window manager standards.

- **Passmode:** Indicates whether the control contains sensitive information. In this case it will not show the text but `(*****)`.

- **Autoselect:** Indicates whether the text will be automatically selected each time the control gains keyboard focus.

### Text View properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/textview.html).

- **Width:** Default width of the text control.

- **Height:** Default height of the text control.

- **Read only:** If it is checked (true) the text cannot be edited.

### List Box properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/listbox.html).

- **Width:** Default width of the list control.

- **Height:** Default height of the list control.

- **Elements:** List of items inside the listbox (text + optional icon). We can add/remove elements using the buttons ![add](./images/plus16.png) ![remove](./images/error16.png) ![retry](./images/retry16.png).

### PopUp Button properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/popup.html).

- **Elements:** List of items inside the popup (text + optional icon). We can add/remove elements using the buttons ![add](./images/plus16.png) ![remove](./images/error16.png) ![retry](./images/retry16.png).

### Table View properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/tableview.html).

- **Width:** Default width of the table control.

- **Height:** Default height of the table control.

- **Columns:** List of table columns. We can add/remove elements using the buttons ![add](./images/plus16.png) ![remove](./images/error16.png) ![retry](./images/retry16.png). The properties for each column are:

    - **Title:** Column title, displayed in the header.

    - **Align:** Column title alignment.

    - **DAlign:** Column data alignment.

    - **Width:** Column width (in pixels).

    - **Min width:** Minimum width allowed for the column (in case it is resizable).

    - **Max width:** Maximum width allowed for the column (in case it is resizable).

    - **Resizable:** If it is checked (true) it will allow the column to be resized with the mouse.

### Image View properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/imageview.html).

- **Width:** Default width of the image control.

- **Height:** Default height of the image control.

- **Scale:** Type of image scaling within the control:

    - **None:** No scaling. The image will be displayed centered at its original resolution. If it does not fit within the control limits, it will be clipped.

    - **Auto:** The image will be scaled to fit the dimensions of the control. Aspect ratio deformations may occur.

    - **Aspect:** The image will be scaled, but maintaining the original aspect ratio. That dimension (horz/vert) that does not match with the control dimension will be centered.

    - **Fit:** The size of the control will be automatically sized to the original size of the image, ignoring the Width/Height parameters.

- **Image:** Relative path between the form location and the icon location. It cannot be changed directly, it is calculated based on the selected icon file. If we put the mouse over the button [...] we will see the complete relative path.

### Date View properties

Calendar control to select a date. It shows a header with the month and year (and navigation buttons), the weekday initials and a grid with the days. Unlike other views, it has no Width/Height properties: its default size is calculated automatically from the font.

- **First day:** First day of the week (first column of the calendar).

    - **Locale:** Taken from the operating system regional settings (default).

    - **Sunday ... Saturday:** Fixed first day, regardless of the system settings.

- **Font:** Only **Font type** and **Font size** can be edited. See [Font properties](#font-properties). The month title and the current day are displayed in bold by the control itself.

> **Important:** If the cell is larger than the default size, the calendar will be centered horizontally and more weeks will be displayed vertically. If it is smaller, only the elements that fit will be displayed: first the header is hidden, then the weekday initials and finally the weeks that do not fit.

> **Important:** The month and weekday names are taken from the operating system language at runtime. In the canvas, the current month is displayed as a preview.

### Custom View properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/view.html).

- **Width:** Default width of the custom control.

- **Height:** Default height of the custom control.

> **Important:** Custom Views allow you to create custom drawings/scenes and interact with them. This must be done at runtime by the application, remaining outside the scope of the Designer.

### Scroll View properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/view.html).

- **Width:** Default width of the custom control.

- **Height:** Default height of the custom control.

> **Important:** Like Custom Views, the drawing and management of Scrollbars must be done at runtime by the application.

### Horizontal Slider properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/slider.html).

- **Width:** Default width of the slider.

### Vertical Slider properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/slider.html).

- **Height:** Default height of the slider.

### Progress Bar properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/progress.html).

- **Width:** Default width of the progress bar.

### Horizontal Line properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/line.html).

- **Length:** Default length of separator line.

### Vertical Line properties

More information in the [official NAppGUI documentation](https://nappgui.com/en/gui/line.html).

- **Length:** Default length of separator line.

