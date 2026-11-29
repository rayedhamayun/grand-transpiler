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
    static int area(Point p) {
        return p.x * p.y;
    }

    public static void run() {
        Object v = new Point(6, 7);
        System.out.println(area((Point) v));
        Point typed = (Point) v;
        System.out.println(typed.sum());
    }
}
