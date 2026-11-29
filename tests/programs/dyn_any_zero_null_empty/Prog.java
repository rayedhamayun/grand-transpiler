public class Prog {
    static String kind(Object v) {
        if (v == null) {
            return "null";
        }
        if (v.equals(0)) {
            return "zero";
        }
        if (v.equals("")) {
            return "empty";
        }
        return "other " + v;
    }

    public static void run() {
        Object v = null;
        System.out.println(kind(v));
        v = 0;
        System.out.println(kind(v));
        v = "";
        System.out.println(kind(v));
        v = 4;
        System.out.println(kind(v));
        v = "x";
        System.out.println(kind(v));
    }
}
