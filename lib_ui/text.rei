let render: (~text: string, ~attr: Notty.A.t) => Component.view_info(_) => Notty.I.t;
let make: (~text: string, ~attr: Notty.A.t=?, unit) => Component.t('msg);
