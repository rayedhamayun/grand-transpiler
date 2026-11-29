public class Prog {
    static int weight(Object value) {
        if (value instanceof Boolean) {
            return (Boolean) value ? 1 : 0;
        }
        if (value instanceof Integer) {
            return (Integer) value == 0 ? 0 : 2;
        }
        return ((String) value).equals("") ? 0 : 2;
    }

    public static void run() {
        Object v = true;
        System.out.println(weight(v));
        v = 0;
        System.out.println(weight(v));
        v = "text";
        System.out.println(weight(v));
        v = 5;
        System.out.println(weight(v) + " " + v);
    }
}
