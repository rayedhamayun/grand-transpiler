class Point {
    int x;
    int y;

    Point(int x, int y) {
        this.x = x;
        this.y = y;
    }

    int sum() {
        return x + y;
    }
}

public class Prog {
    public static void run() {
        Object v = new Point(1, 2);
        if (v instanceof Point) {
            System.out.println(((Point) v).sum());
            v = 10;
            System.out.println((Integer) v + 1);
            v = "after";
            System.out.println(v + "!");
        }
        v = new Point(5, 5);
        if (v instanceof Point) {
            int s = ((Point) v).sum();
            v = s * 2;
        }
        System.out.println(v instanceof Integer ? "doubled " + v : "unchanged");
    }
}
