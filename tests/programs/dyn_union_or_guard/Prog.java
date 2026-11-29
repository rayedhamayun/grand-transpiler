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
    static String small(Object v) {
        return !(v instanceof Point) || ((Point) v).sum() < 5 ? "small" : "large point";
    }

    public static void run() {
        System.out.println(small(new Point(1, 1)));
        System.out.println(small(new Point(9, 9)));
        System.out.println(small("text"));
    }
}
