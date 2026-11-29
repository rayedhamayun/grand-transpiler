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
        if (v == null) {
            return "none";
        }
        if (v instanceof Point) {
            return "at " + ((Point) v).x + "/" + ((Point) v).y;
        }
        return "named " + v + " (" + ((String) v).length() + ")";
    }

    public static void run() {
        Object where = null;
        System.out.println(label(where));
        where = "home";
        System.out.println(label(where));
        Point p = new Point(4, 2);
        where = p;
        System.out.println(label(where));
        p.y = p.y * 10;
        System.out.println(label(where));
    }
}
