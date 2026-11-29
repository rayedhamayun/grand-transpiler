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
    static int size(Object v) {
        if (v instanceof Point) {
            return ((Point) v).sum();
        }
        if (v instanceof String) {
            return 100;
        }
        return (Integer) v * 2;
    }

    public static void run() {
        System.out.println(size(new Point(2, 5)));
        System.out.println(size("abc"));
        System.out.println(size(21));
    }
}
