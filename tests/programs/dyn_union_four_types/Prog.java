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
    static String kind(Object v) {
        if (v instanceof Boolean) {
            return (Boolean) v ? "yes" : "no";
        }
        if (v instanceof Integer) {
            return "n" + ((Integer) v + 1);
        }
        if (v instanceof Point) {
            return "p" + ((Point) v).sum();
        }
        return "s" + v;
    }

    public static void run() {
        System.out.println(kind(true));
        System.out.println(kind(false));
        System.out.println(kind(9));
        System.out.println(kind(new Point(4, 5)));
        System.out.println(kind("x"));
    }
}
