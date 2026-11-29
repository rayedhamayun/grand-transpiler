class Grid {
    int width = 4;
    int height = 3;
    int cells = width * height;
    String label = "grid " + width + "x" + height;
    int visits = 0;

    Grid(int scale) {
        width = width * scale;
        visits = cells;
    }

    String describe() {
        return label + " now " + width + "x" + height + ", cells " + cells + ", visits " + visits;
    }
}

public class Prog {
    public static void run() {
        System.out.println(new Grid(1).describe());
        System.out.println(new Grid(3).describe());
        Grid g = new Grid(2);
        g.cells = g.width * g.height;
        System.out.println(g.describe());
    }
}
