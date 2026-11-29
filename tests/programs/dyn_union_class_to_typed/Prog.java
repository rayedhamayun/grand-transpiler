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
    static Point shift(Point p, int by) {
        return new Point(p.x + by, p.y + by);
    }

    public static void run() {
        Object v = 3;
        v = new Point(1, 2);
        if (v instanceof Point) {
            Point typed = (Point) v;
            System.out.println(shift(typed, 10).sum());
            System.out.println(shift((Point) v, 1).x);
        }
    }
}
