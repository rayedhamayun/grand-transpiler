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
    static String positive(Object v) {
        return v instanceof Point && ((Point) v).x > 0 ? "positive point" : "something else";
    }

    public static void run() {
        System.out.println(positive(new Point(3, 0)));
        System.out.println(positive(new Point(-3, 0)));
        System.out.println(positive(5));
    }
}
