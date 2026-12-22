## component

Component inventory of the markdown view lane. Row order is creation order: the z cell is the child index of the component (0 = back) and therefore the z-order. In this lane each component takes the view bounds reduced by the window padding. A row with a primary cell is different: its component becomes a child of the content of the component whose z cell the primary cell names, and it takes the bounds of that content. The style cell names the registered style of the component.

+----+-----------------------+-----------+-------+------+------------+---------+---------------+
| z  | type                  | parameter | image | dark | style      | primary | event         |
+====+=======================+===========+=======+======+============+=========+===============+
| 0  | textEditor            | winsize   |       |      | textEditor |         | terminalInput |
+----+-----------------------+-----------+-------+------+------------+---------+---------------+
| 1  | imagePreviewComponent | images    |       |      |            | 0       |               |
+----+-----------------------+-----------+-------+------+------------+---------+---------------+
