public class Prog {
    static String show(Object value) {
        return "[" + value + "]";
    }

    static Object bump(Object value) {
        if (value instanceof Integer) {
            return (Integer) value + 1;
        }
        return (String) value + 1;
    }

    public static void run() {
        Object item = 41;
        System.out.println(show(item));
        item = bump(item);
        System.out.println(item);
        item = "forty";
        System.out.println(show(item));
        item = bump(item);
        System.out.println(item);
        if (item.equals("forty1")) {
            System.out.println("text now");
        }

        Object flag = 0;
        if (flag instanceof Integer ? (Integer) flag != 0 : !((String) flag).equals("")) {
            System.out.println("never");
        }
        flag = "set";
        if (flag instanceof Integer ? (Integer) flag != 0 : !((String) flag).equals("")) {
            System.out.println("truthy " + flag);
        }
    }
}
