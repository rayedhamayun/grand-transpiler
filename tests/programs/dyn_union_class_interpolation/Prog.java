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
    static String label(Object v) {
        if (v instanceof Point) {
            return "(" + ((Point) v).x + ", " + ((Point) v).y + ")";
        }
        return "[" + v + "]";
    }

    public static void run() {
        System.out.println(label(new Point(3, 4)));
        System.out.println(label(8));
        System.out.println(label("eight"));
    }
}
