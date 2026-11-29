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
    static String check(Object v) {
        if (v instanceof Integer) {
            return (Integer) v != 0 ? "truthy" : "falsy";
        }
        if (v instanceof String) {
            return !((String) v).equals("") ? "truthy" : "falsy";
        }
        return v != null ? "truthy" : "falsy";
    }

    public static void run() {
        System.out.println(check(new Point(0, 0)));
        System.out.println(check(0));
        System.out.println(check(3));
        System.out.println(check(""));
        System.out.println(check("a"));
    }
}
