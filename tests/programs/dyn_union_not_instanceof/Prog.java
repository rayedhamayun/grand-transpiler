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
    static int measure(Object v) {
        if (!(v instanceof Point)) {
            return (Integer) v * 2;
        }
        return ((Point) v).sum();
    }

    static String label(Object v) {
        return !(v instanceof Point) ? "plain " + ((Integer) v + 1) : "point " + ((Point) v).x;
    }

    public static void run() {
        System.out.println(measure(5));
        System.out.println(measure(new Point(3, 4)));
        System.out.println(label(9));
        System.out.println(label(new Point(8, 0)));
    }
}
